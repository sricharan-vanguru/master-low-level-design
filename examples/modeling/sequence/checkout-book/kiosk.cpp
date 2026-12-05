// MOD-09 example: kiosk and collaborator implementations.
//
// Ownership and thread safety: see kiosk.hpp.
#include "kiosk.hpp"

#include <algorithm>
#include <utility>

namespace lld::modeling::sequence {

void MemberDirectory::add(std::string card, Member member) {
    by_card_.insert_or_assign(std::move(card), std::move(member));
}

std::optional<Member> MemberDirectory::find_by_card(const std::string& card) const {
    const auto found = by_card_.find(card);
    if (found == by_card_.end()) return std::nullopt;
    return found->second;
}

void Catalog::add(std::string barcode, std::string title) {
    copies_.insert_or_assign(std::move(barcode), Copy{std::move(title), true});
}

bool Catalog::is_on_shelf(const std::string& barcode) const {
    const auto found = copies_.find(barcode);
    return found != copies_.end() && found->second.on_shelf;
}

const std::string& Catalog::title_of(const std::string& barcode) const {
    return copies_.at(barcode).title;
}

void Catalog::mark_lent(const std::string& barcode) { copies_.at(barcode).on_shelf = false; }

void LoanLedger::open(Loan loan) { loans_.push_back(std::move(loan)); }

int LoanLedger::count_for(const std::string& member_id) const {
    return static_cast<int>(std::count_if(loans_.begin(), loans_.end(), [&](const Loan& loan) {
        return loan.member_id == member_id;
    }));
}

bool ReceiptPrinter::print(const Receipt& receipt) {
    if (sheets_ == 0) return false;
    --sheets_;
    ++printed_;
    out_ << "Receipt: " << receipt.member_name << " | " << receipt.title << " | due day "
         << receipt.due_day << '\n';
    return true;
}

std::string_view describe(Outcome outcome) noexcept {
    switch (outcome) {
        case Outcome::lent: return "lent";
        case Outcome::lent_without_receipt: return "lent, but no receipt (printer out of paper)";
        case Outcome::unknown_card: return "refused: unknown card";
        case Outcome::not_on_shelf: return "refused: copy not on the shelf";
        case Outcome::at_loan_limit: return "refused: loan limit reached";
    }
    return "unknown outcome";
}

// [snippet:check-out]
// The scenario the sequence diagram draws: three questions, then three
// changes. Each refusal returns at once, before anything has changed.
Outcome Kiosk::check_out(const std::string& card, const std::string& barcode, int today) {
    // A copy of the member, or an empty optional for an unknown card.
    const std::optional<Member> member = members_.find_by_card(card);
    if (!member) return Outcome::unknown_card;  // empty optional: no such card
    // Also false for a barcode the catalog does not know.
    if (!catalog_.is_on_shelf(barcode)) return Outcome::not_on_shelf;
    // `member->id` reads a field of the Member inside the optional (safe:
    // the line above it returned if it was empty). `>=` because a member at
    // their limit, 2 loans of 2, may not take a third.
    if (ledger_.count_for(member->id) >= member->loan_limit) return Outcome::at_loan_limit;

    // Every check has passed; now change things. The loan is recorded before
    // the receipt is printed, so a printer fault cannot lose a loan.
    const int due_day = today + loan_days_;
    ledger_.open({barcode, member->id, due_day});
    catalog_.mark_lent(barcode);
    // The braces build a temporary Receipt (name, title, due day) for print.
    // title_of cannot throw here: is_on_shelf was true, so the copy exists.
    if (!printer_.print({member->name, catalog_.title_of(barcode), due_day})) {
        return Outcome::lent_without_receipt;
    }
    return Outcome::lent;
}
// [/snippet:check-out]

}  // namespace lld::modeling::sequence
