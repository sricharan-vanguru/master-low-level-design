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
Copy::Copy(Barcode barcode, Isbn isbn) : barcode_(std::move(barcode)), isbn_(std::move(isbn)) {}

void Copy::lend(MemberId member, Date due) {
    const auto* held = std::get_if<OnHoldShelf>(&status_);
    const bool allowed = std::holds_alternative<OnShelf>(status_) ||
                         (held != nullptr && held->member == member);
    if (!allowed) wrong_state(*this, "lend");
    status_ = OnLoan{member, due, 0};
}

void Copy::renew(Date new_due) {
    auto* loan = std::get_if<OnLoan>(&status_);
    if (loan == nullptr) wrong_state(*this, "renew");
    loan->due = new_due;
    ++loan->renewals;
}

OnLoan Copy::take_back() {
    const auto* loan = std::get_if<OnLoan>(&status_);
    if (loan == nullptr) wrong_state(*this, "take back");
    const OnLoan ended = *loan;  // copy it out before the variant changes
    status_ = OnShelf{};
    return ended;
}

void Copy::set_aside(MemberId member, Date until) {
    if (!std::holds_alternative<OnShelf>(status_)) wrong_state(*this, "set aside");
    status_ = OnHoldShelf{member, until};
}

void Copy::reshelve() {
    if (!std::holds_alternative<OnHoldShelf>(status_)) wrong_state(*this, "reshelve");
    status_ = OnShelf{};
}
// [/snippet:copy-functions]

}  // namespace library
