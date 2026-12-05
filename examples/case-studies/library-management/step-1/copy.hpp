// A copy is one physical book with a barcode. Its status says where it
// is, and who it is for, in one value.
#pragma once

#include "types.hpp"

#include <variant>

namespace library {

// [snippet:status]
// The three places a copy can be. Each is its own small struct holding
// only the data that makes sense in that place.
// On the open shelf: anyone may borrow it, and there is nothing to record.
struct OnShelf {};
// Out with a member: who has it, when it is due back, and how many times
// the loan has been renewed (it starts at 0).
struct OnLoan {
    MemberId member;
    Date due;
    int renewals = 0;
};
// Set aside for a member who placed a hold. `until` is the last day
// they can collect it.
struct OnHoldShelf {
    MemberId member;
    Date until;
};
// A std::variant holds exactly one of the listed types at a time, like a
// box with one compartment that can take any one of three shapes. So a
// copy is on the shelf, or on loan, or on the hold shelf, never two at
// once, and the borrower and due date exist only while it is on loan.
// std::holds_alternative<OnLoan>(status) asks which one it holds, and
// std::get_if<OnLoan>(&status) gives a pointer to it, or nullptr if the
// variant holds something else.
using CopyStatus = std::variant<OnShelf, OnLoan, OnHoldShelf>;
// [/snippet:status]

// [snippet:copy]
// Each change of status checks the copy's own state, and throws
// std::logic_error if it is called from the wrong one: that is a bug in
// the caller. The Library checks first, and reports the expected
// refusals ("that copy is out") as values.
// A Copy is an entity: it is known by its barcode, and its status changes
// over time. It names its title by ISBN (a value), not by a pointer, so a
// Copy can be copied, stored, and loaded on its own.
class Copy {
public:
    Copy(Barcode barcode, Isbn isbn);  // a new copy starts on the shelf

    const Barcode& barcode() const { return barcode_; }
    const Isbn& isbn() const { return isbn_; }
    // Read-only access to the status: callers can look, but can change it
    // only through the five functions below, which enforce the rules.
    const CopyStatus& status() const { return status_; }

    // From OnShelf, or from OnHoldShelf for this member. Becomes OnLoan to
    // `member`, due on `due`, with no renewals yet.
    void lend(MemberId member, Date due);
    // From OnLoan; counts the renewal. Sets the new due date and adds 1 to
    // renewals; the borrower stays the same.
    void renew(Date new_due);
    // From OnLoan to OnShelf. Returns the loan that ended, for the fine.
    OnLoan take_back();
    // From OnShelf. Becomes OnHoldShelf for `member`, to collect by `until`.
    void set_aside(MemberId member, Date until);
    // From OnHoldShelf to OnShelf.
    void reshelve();

private:
    Barcode barcode_;
    Isbn isbn_;
    // Starts as OnShelf{}: a new copy is on the open shelf.
    CopyStatus status_ = OnShelf{};
};
// [/snippet:copy]

}  // namespace library
