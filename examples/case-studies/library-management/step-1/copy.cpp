#include "copy.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace library {

namespace {

[[noreturn]] void wrong_state(const Copy& copy, const char* action) {
    throw std::logic_error(std::string("copy ") + copy.barcode().str() + ": cannot " + action +
                           " from its current status");
}

}  // namespace

// [snippet:copy-functions]
// Each function below first checks that the copy is in a status it may
// leave, and otherwise calls wrong_state (defined just above this part of
// the file). wrong_state throws std::logic_error naming the barcode and
// the action, and is marked [[noreturn]]: it never comes back, so the line
// after `if (...) wrong_state(...)` runs only when the check passed.

// The barcode and ISBN were already checked when they were made; they are
// moved in, and status_ starts as OnShelf{} (see copy.hpp).
Copy::Copy(Barcode barcode, Isbn isbn) : barcode_(std::move(barcode)), isbn_(std::move(isbn)) {}

// Lending is allowed from the open shelf (to anyone), or from the hold
// shelf only to the member it was set aside for.
void Copy::lend(MemberId member, Date due) {
    // A pointer to the OnHoldShelf inside status_, or nullptr if the copy
    // is in another status.
    const auto* held = std::get_if<OnHoldShelf>(&status_);
    // `held != nullptr` is tested first: `&&` stops at a false left side,
    // so held->member is read only when there is an OnHoldShelf to read.
    const bool allowed = std::holds_alternative<OnShelf>(status_) ||
                         (held != nullptr && held->member == member);
    if (!allowed) wrong_state(*this, "lend");
    // Assigning a new alternative replaces the old one: the OnHoldShelf (if
    // any) is destroyed, so `held` must not be used after this line.
    status_ = OnLoan{member, due, 0};
}

// Only a copy on loan can be renewed. The loan is changed in place: the
// borrower stays, the due date moves, and the count goes up by one.
void Copy::renew(Date new_due) {
    // Not const: this pointer is used to change the OnLoan inside status_.
    auto* loan = std::get_if<OnLoan>(&status_);
    if (loan == nullptr) wrong_state(*this, "renew");
    loan->due = new_due;
    ++loan->renewals;
}

// Ends a loan. The caller needs the old loan (who had it, and when it was
// due) to work out a fine, so it is returned by value.
OnLoan Copy::take_back() {
    const auto* loan = std::get_if<OnLoan>(&status_);
    if (loan == nullptr) wrong_state(*this, "take back");
    const OnLoan ended = *loan;  // copy it out before the variant changes
    // From here the OnLoan that `loan` pointed to no longer exists;
    // `ended` is a separate copy, so it is still safe to return.
    status_ = OnShelf{};
    return ended;
}

// Puts a copy from the open shelf on the hold shelf for one member. A copy
// on loan or already set aside cannot be set aside again.
void Copy::set_aside(MemberId member, Date until) {
    if (!std::holds_alternative<OnShelf>(status_)) wrong_state(*this, "set aside");
    status_ = OnHoldShelf{member, until};
}

// Takes a copy off the hold shelf (not collected, or the hold cancelled)
// and puts it back on the open shelf.
void Copy::reshelve() {
    if (!std::holds_alternative<OnHoldShelf>(status_)) wrong_state(*this, "reshelve");
    status_ = OnShelf{};
}
// [/snippet:copy-functions]

}  // namespace library
