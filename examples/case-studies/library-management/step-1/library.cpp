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
    titles_.save(Title{isbn, std::move(name), std::move(author), std::nullopt});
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
// Lends one copy to one member, due loan_days (21) after `today`. Returns
// ok, or the first reason it refuses; a refusal changes nothing. The
// pattern of every use case here: load copies of the records, check,
// change the local copies, save them back.
Outcome Library::check_out(MemberId id, const Barcode& barcode, Date today) {
    // find returns a std::optional: empty if there is no such record.
    // `!member` is true when it is empty. member->fines() reads the Member
    // inside, like a pointer; it is safe only after that check.
    const std::optional<Member> member = members_.find(id);
    if (!member) return Outcome::unknown_member;
    // Not const: this local copy of the Copy is changed by lend below.
    std::optional<Copy> copy = copies_.find(barcode);
    if (!copy) return Outcome::unknown_copy;

    // The member's checks first: owing 5.00 or more blocks (>=, so exactly
    // 5.00 blocks too), and so does having max_loans (5) copies already.
    if (member->fines() >= policy_.blocking_fines) return Outcome::fines_owed;
    // size() is an unsigned std::size_t and max_loans an int; the cast
    // makes both sides the same kind of number, so the compiler does not
    // warn about comparing signed with unsigned.
    if (copies_.on_loan_to(id).size() >= static_cast<std::size_t>(policy_.max_loans)) {
        return Outcome::loan_limit;  // INV-2
    }
    // Then the copy's: out with anyone (this member included) is refused.
    if (std::holds_alternative<OnLoan>(copy->status())) return Outcome::on_loan;
    // `if (declaration)` declares `held` and enters the block only when it
    // is not nullptr, that is, when the copy is on the hold shelf. A copy
    // set aside for this member falls through and may be lent.
    if (const auto* held = std::get_if<OnHoldShelf>(&copy->status())) {
        if (held->member != id) return Outcome::held_for_another;  // INV-4
    }

    // Every check passed, so lend cannot throw here. days{21} is a length
    // of time in days; adding it to a Date gives the due date. The change
    // is only on the local copy until save stores it.
    copy->lend(id, today + days{policy_.loan_days});
    copies_.save(*copy);
    return Outcome::ok;
}
// [/snippet:check-out]

// [snippet:renew]
// Extends a loan: the new due date is loan_days (21) from `today`, not
// from the old due date. Refused unless the copy is on loan to this
// member, they owe less than 5.00, the loan is not overdue, it has been
// renewed fewer than max_renewals (2) times, and nobody waits for the title.
Outcome Library::renew(MemberId id, const Barcode& barcode, Date today) {
    const std::optional<Member> member = members_.find(id);
    if (!member) return Outcome::unknown_member;
    std::optional<Copy> copy = copies_.find(barcode);
    if (!copy) return Outcome::unknown_copy;

    // A pointer to the OnLoan inside the local copy's status, or nullptr if
    // it is not on loan. `||` stops at a true left side, so loan->member
    // is read only when `loan` points at something.
    const auto* loan = std::get_if<OnLoan>(&copy->status());
    if (loan == nullptr || loan->member != id) return Outcome::not_your_loan;
    if (member->fines() >= policy_.blocking_fines) return Outcome::fines_owed;
    // `>`, so renewing on the due date itself is allowed.
    if (today > loan->due) return Outcome::overdue;
    if (loan->renewals >= policy_.max_renewals) return Outcome::renewal_limit;
    // A missing title is treated as "nobody waiting"; a title whose hold is
    // set means another member is waiting, so the copy must come back.
    const std::optional<Title> title = titles_.find(copy->isbn());
    if (title && title->hold) return Outcome::holds_waiting;

    copy->renew(today + days{policy_.loan_days});  // `loan` is not used after this
    copies_.save(*copy);
    return Outcome::ok;
}
// [/snippet:renew]

// [snippet:check-in]
// A copy comes back to the desk. Ends the loan, charges the borrower for
// each day late (capped), and passes the copy to the member waiting for
// its title, if any. The result (a CheckIn) carries the outcome, the fine
// in cents, and who the copy was set aside for. Changes three records:
// the copy, the title (its hold), and the member (the fine).
CheckIn Library::check_in(const Barcode& barcode, Date today) {
    std::optional<Copy> copy = copies_.find(barcode);
    // The braces build the CheckIn result from its members in order:
    // outcome, fine, set_aside_for. A refusal charges nothing and sets
    // nothing aside.
    if (!copy) return {Outcome::unknown_copy, 0, std::nullopt};
    if (!std::holds_alternative<OnLoan>(copy->status())) {
        return {Outcome::not_on_loan, 0, std::nullopt};
    }
    std::optional<Title> title = titles_.find(copy->isbn());
    std::optional<Member> member;  // starts empty; filled just below
    // An inner block, so `loan` exists only between these braces. loan is
    // a reference into the copy's status, and take_back below replaces
    // that OnLoan; ending its scope here means it cannot be used after.
    // std::get<OnLoan> would throw if the status were not OnLoan, but the
    // check above has ruled that out.
    {
        const auto& loan = std::get<OnLoan>(copy->status());
        member = members_.find(loan.member);
    }
    // A copy whose title or borrower is missing means the stored data is
    // broken, which is a bug, not something to tell the desk: it throws.
    if (!title || !member) throw std::logic_error("copy refers to a missing title or member");

    // Work out every change on local copies first ...
    const OnLoan ended = copy->take_back();
    // Subtracting two Dates gives a number of days; .count() turns it into
    // a plain integer. Zero (back on the due date) or less is not late.
    const std::int64_t days_late = (today - ended.due).count();
    Cents fine = 0;
    if (days_late > 0) {
        // 25 cents a day, but never more than fine_cap: 3 days late is
        // min(75, 1000) = 75, and 63 days late is min(1575, 1000) = 1000.
        // Both arguments are 64-bit integers, as std::min requires.
        fine = std::min(days_late * policy_.fine_per_day, policy_.fine_cap);
        member->charge(fine);
    }
    // The copy is now OnShelf; route may set it aside for the waiting
    // member and clear the title's hold. Both changes are to local copies.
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
// Decides where a copy that has just come free goes. The copy must be on
// the open shelf (set_aside throws std::logic_error otherwise); every
// caller makes sure of that first. Both parameters are references to the
// caller's local copies, so route changes those, and the caller saves
// them. `const` at the end means route does not change the Library
// itself. Returns the member the copy was set aside for, or std::nullopt.
std::optional<MemberId> Library::route(Copy& copy, Title& title, Date today) const {
    if (!title.hold) return std::nullopt;  // stays on the shelf
    // Read the waiting member out first: after reset() the optional is
    // empty, and *title.hold would then be undefined behaviour.
    const MemberId waiting = *title.hold;
    title.hold.reset();  // the hold is met, so nobody waits any more
    // The member may collect it until hold_days (3) after today, inclusive.
    copy.set_aside(waiting, today + days{policy_.hold_days});
    return waiting;
}
// [/snippet:route]

// [snippet:holds]
// A member asks to wait for a title. Allowed only when no copy of it is
// on the open shelf (borrow that instead), the member does not already
// have a copy of it (on loan or set aside), and, in step 1, nobody else
// is waiting. The checks only read; the one change is the hold, saved
// with the title.
Outcome Library::place_hold(MemberId id, const Isbn& isbn) {
    // Only whether the member exists matters here: an empty optional is
    // false, so !find(...) means "no such member".
    if (!members_.find(id)) return Outcome::unknown_member;
    std::optional<Title> title = titles_.find(isbn);
    if (!title) return Outcome::unknown_title;

    // copies_of returns a new vector; the loop keeps it alive while it
    // runs. The first copy that gives a reason to refuse ends the search.
    for (const Copy& copy : copies_.copies_of(isbn)) {
        if (std::holds_alternative<OnShelf>(copy.status())) return Outcome::copy_on_shelf;
        // `if (declaration; condition)`: `loan` is declared, then the
        // condition is tested, and `loan` exists only inside this if.
        // `loan && ...` checks it is not nullptr before reading it.
        if (const auto* loan = std::get_if<OnLoan>(&copy.status()); loan && loan->member == id) {
            return Outcome::has_a_copy;
        }
        // The same for a copy already set aside for this member: their
        // hold was met, and a copy is waiting for them to collect.
        if (const auto* held = std::get_if<OnHoldShelf>(&copy.status());
            held && held->member == id) {
            return Outcome::has_a_copy;
        }
    }
    // Comparing an optional with a MemberId is true only when the optional
    // holds that same id; an empty optional never equals one.
    if (title->hold == id) return Outcome::already_held;
    // Holds someone else: step 1 has room for only one waiting member.
    if (title->hold) return Outcome::hold_taken;

    title->hold = id;  // stores the id in the optional
    titles_.save(*title);
    return Outcome::ok;
}

// A member stops waiting. Either they are still waiting (just clear the
// hold), or their hold was already met and a copy is set aside for them
// (put it back and pass it on). Anything else is no_hold.
Outcome Library::cancel_hold(MemberId id, const Isbn& isbn, Date today) {
    std::optional<Title> title = titles_.find(isbn);
    if (!title) return Outcome::unknown_title;
    if (title->hold == id) {
        title->hold.reset();  // empty the optional: nobody waits now
        titles_.save(*title);
        return Outcome::ok;
    }
    // The hold may already have a copy set aside: free it for the next.
    // `Copy copy` (not const Copy&) gives each pass its own copy, which
    // this loop changes and saves.
    for (Copy copy : copies_.copies_of(isbn)) {
        const auto* held = std::get_if<OnHoldShelf>(&copy.status());
        if (held != nullptr && held->member == id) {
            copy.reshelve();             // back to OnShelf; `held` must not be read now
            route(copy, *title, today);  // to whoever holds the title now, if anyone
            copies_.save(copy);
            titles_.save(*title);
            return Outcome::ok;
        }
    }
    return Outcome::no_hold;
}

// The morning job. Every copy whose last collection day is before today
// goes back on the shelf and then through route, so it is set aside for
// the next waiting member if there is one. Returns the barcodes of the
// copies it moved, either way.
std::vector<Barcode> Library::expire_holds(Date today) {
    std::vector<Barcode> moved;
    // on_hold_shelf returns a separate list of copies, taken before the
    // loop starts, so saving inside the loop does not disturb the loop.
    for (Copy copy : copies_.on_hold_shelf()) {
        // `<=`: on the last day itself the copy can still be collected, so
        // it is skipped; `continue` moves on to the next copy.
        if (today <= std::get<OnHoldShelf>(copy.status()).until) continue;
        // Loaded fresh for each copy, so two copies of one title see each
        // other's changes to its hold.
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

}  // namespace library
