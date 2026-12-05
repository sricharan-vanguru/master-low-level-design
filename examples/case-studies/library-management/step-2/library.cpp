#include "library.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace library {

using std::chrono::days;

Library::Library(TitleRepository& titles, CopyRepository& copies, MemberRepository& members,
                 Policy policy)
    : titles_(titles), copies_(copies), members_(members), policy_(policy) {}

// [snippet:setup]
void Library::add_title(const Isbn& isbn, std::string name, std::string author) {
    if (titles_.find(isbn)) throw std::invalid_argument("title already listed: " + isbn.str());
    titles_.save(Title{isbn, std::move(name), std::move(author), HoldQueue{}});
}

void Library::add_copy(const Barcode& barcode, const Isbn& isbn, Date today) {
    std::optional<Title> title = titles_.find(isbn);
    if (!title) throw std::invalid_argument("no such title: " + isbn.str());
    if (copies_.find(barcode)) throw std::invalid_argument("barcode in use: " + barcode.str());
    Copy copy(barcode, isbn);
    route(copy, *title, today);  // INV-3: a new copy goes to a waiting member first
    copies_.save(copy);
    titles_.save(*title);
}

void Library::add_member(MemberId id, std::string name) {
    if (members_.find(id)) throw std::invalid_argument("member already exists");
    members_.save(Member(id, std::move(name)));
}
// [/snippet:setup]

// [snippet:check-out]
Outcome Library::check_out(MemberId id, const Barcode& barcode, Date today) {
    const std::optional<Member> member = members_.find(id);
    if (!member) return Outcome::unknown_member;
    std::optional<Copy> copy = copies_.find(barcode);
    if (!copy) return Outcome::unknown_copy;

    if (member->fines() >= policy_.blocking_fines) return Outcome::fines_owed;
    if (copies_.on_loan_to(id).size() >= static_cast<std::size_t>(policy_.max_loans)) {
        return Outcome::loan_limit;  // INV-2
    }
    if (std::holds_alternative<OnLoan>(copy->status())) return Outcome::on_loan;
    if (const auto* held = std::get_if<OnHoldShelf>(&copy->status())) {
        if (held->member != id) return Outcome::held_for_another;  // INV-4
    }

    copy->lend(id, today + days{policy_.loan_days});
    copies_.save(*copy);
    return Outcome::ok;
}
// [/snippet:check-out]

// [snippet:renew]
Outcome Library::renew(MemberId id, const Barcode& barcode, Date today) {
    const std::optional<Member> member = members_.find(id);
    if (!member) return Outcome::unknown_member;
    std::optional<Copy> copy = copies_.find(barcode);
    if (!copy) return Outcome::unknown_copy;

    const auto* loan = std::get_if<OnLoan>(&copy->status());
    if (loan == nullptr || loan->member != id) return Outcome::not_your_loan;
    if (member->fines() >= policy_.blocking_fines) return Outcome::fines_owed;
    if (today > loan->due) return Outcome::overdue;
    if (loan->renewals >= policy_.max_renewals) return Outcome::renewal_limit;
    const std::optional<Title> title = titles_.find(copy->isbn());
    if (title && !title->holds.empty()) return Outcome::holds_waiting;

    copy->renew(today + days{policy_.loan_days});  // `loan` is not used after this
    copies_.save(*copy);
    return Outcome::ok;
}
// [/snippet:renew]

// [snippet:check-in]
CheckIn Library::check_in(const Barcode& barcode, Date today) {
    std::optional<Copy> copy = copies_.find(barcode);
    if (!copy) return {Outcome::unknown_copy, 0, std::nullopt};
    if (!std::holds_alternative<OnLoan>(copy->status())) {
        return {Outcome::not_on_loan, 0, std::nullopt};
    }
    std::optional<Title> title = titles_.find(copy->isbn());
    std::optional<Member> member;
    {
        const auto& loan = std::get<OnLoan>(copy->status());
        member = members_.find(loan.member);
    }
    if (!title || !member) throw std::logic_error("copy refers to a missing title or member");

    // Work out every change on local copies first ...
    const OnLoan ended = copy->take_back();
    const std::int64_t days_late = (today - ended.due).count();
    Cents fine = 0;
    if (days_late > 0) {
        fine = std::min(days_late * policy_.fine_per_day, policy_.fine_cap);
        member->charge(fine);
    }
    const std::optional<MemberId> next = route(*copy, *title, today);

    // ... then save them. In memory no save can fail; with a database
    // these three saves belong in one transaction.
    copies_.save(*copy);
    titles_.save(*title);
    members_.save(*member);
    return {Outcome::ok, fine, next};
}
// [/snippet:check-in]

// [snippet:route]
// Step 2: the same job as in step 1, but the next member now comes from
// the front of the title's queue. The copy must be on the open shelf
// (set_aside throws std::logic_error otherwise); every caller ensures it.
// Changes the caller's local copy and title, which the caller saves.
// Returns who the copy was set aside for, or std::nullopt.
std::optional<MemberId> Library::route(Copy& copy, Title& title, Date today) const {
    // pop removes the member who has waited longest and returns them, or
    // returns nullopt if nobody waits. Removing them here is what "the
    // hold is met" means: they no longer wait in the queue.
    const std::optional<MemberId> next = title.holds.pop();  // FR-11: in order
    if (!next) return std::nullopt;                          // stays on the shelf
    // *next reads the MemberId out of the optional, known not to be empty.
    copy.set_aside(*next, today + days{policy_.hold_days});
    return next;
}
// [/snippet:route]

// [snippet:holds]
// Step 2: the same checks on the copies as in step 1. What changed is the
// end: instead of "already this member" and "someone else", the queue
// itself refuses a second place for the same member, and any number of
// other members may join behind.
Outcome Library::place_hold(MemberId id, const Isbn& isbn) {
    if (!members_.find(id)) return Outcome::unknown_member;
    std::optional<Title> title = titles_.find(isbn);
    if (!title) return Outcome::unknown_title;

    // Refuse if a copy is on the open shelf, or this member already has a
    // copy (on loan, or set aside). `if (declaration; condition)` keeps
    // each pointer inside its own if; `loan &&` checks it is not nullptr.
    for (const Copy& copy : copies_.copies_of(isbn)) {
        if (std::holds_alternative<OnShelf>(copy.status())) return Outcome::copy_on_shelf;
        if (const auto* loan = std::get_if<OnLoan>(&copy.status()); loan && loan->member == id) {
            return Outcome::has_a_copy;
        }
        if (const auto* held = std::get_if<OnHoldShelf>(&copy.status());
            held && held->member == id) {
            return Outcome::has_a_copy;
        }
    }
    // add joins the queue at the back, or returns false (and changes
    // nothing) if this member is already in it.
    if (!title->holds.add(id)) return Outcome::already_held;
    titles_.save(*title);
    return Outcome::ok;
}

// A member stops waiting. If they are still in the queue, they leave it
// and the others move up. If they have left it because a copy was set
// aside for them, that copy goes back and on to the next in the queue.
Outcome Library::cancel_hold(MemberId id, const Isbn& isbn, Date today) {
    std::optional<Title> title = titles_.find(isbn);
    if (!title) return Outcome::unknown_title;
    // remove returns true only if the member was in the queue.
    if (title->holds.remove(id)) {
        titles_.save(*title);
        return Outcome::ok;
    }
    // The hold may already have a copy set aside: free it for the next.
    // `Copy copy` (not const Copy&): each pass has its own copy to change.
    for (Copy copy : copies_.copies_of(isbn)) {
        const auto* held = std::get_if<OnHoldShelf>(&copy.status());
        if (held != nullptr && held->member == id) {
            copy.reshelve();             // back to OnShelf; `held` must not be read now
            route(copy, *title, today);  // to the front of the queue, if anyone
            copies_.save(copy);
            titles_.save(*title);
            return Outcome::ok;
        }
    }
    return Outcome::no_hold;
}

// The morning job, unchanged from step 1: each copy not collected by its
// last day goes back on the shelf and through route, which now offers it
// to the next member in the queue. Returns the barcodes of the copies it
// moved. The list of copies is taken before the loop, so saving inside the
// loop does not disturb it; `<=` keeps a copy on its last day.
std::vector<Barcode> Library::expire_holds(Date today) {
    std::vector<Barcode> moved;
    for (Copy copy : copies_.on_hold_shelf()) {
        if (today <= std::get<OnHoldShelf>(copy.status()).until) continue;
        std::optional<Title> title = titles_.find(copy.isbn());
        if (!title) throw std::logic_error("copy refers to a missing title");
        copy.reshelve();
        route(copy, *title, today);
        copies_.save(copy);
        titles_.save(*title);
        moved.push_back(copy.barcode());
    }
    return moved;
}
// [/snippet:holds]

// [snippet:pay]
Outcome Library::pay(MemberId id, Cents amount) {
    std::optional<Member> member = members_.find(id);
    if (!member) return Outcome::unknown_member;
    if (amount <= 0 || amount > member->fines()) return Outcome::bad_amount;
    member->pay(amount);
    members_.save(*member);
    return Outcome::ok;
}
// [/snippet:pay]

std::vector<Copy> Library::loans_of(MemberId member) const { return copies_.on_loan_to(member); }

// [snippet:position]
std::optional<std::size_t> Library::hold_position(MemberId member, const Isbn& isbn) const {
    const std::optional<Title> title = titles_.find(isbn);
    if (!title) return std::nullopt;
    return title->holds.position(member);
}
// [/snippet:position]

}  // namespace library
