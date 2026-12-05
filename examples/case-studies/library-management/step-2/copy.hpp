// A copy is one physical book with a barcode. Its status says where it
// is, and who it is for, in one value.
#pragma once

#include "types.hpp"

#include <variant>

namespace library {

// [snippet:status]
struct OnShelf {};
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
using CopyStatus = std::variant<OnShelf, OnLoan, OnHoldShelf>;
// [/snippet:status]

// [snippet:copy]
// Each change of status checks the copy's own state, and throws
// std::logic_error if it is called from the wrong one: that is a bug in
// the caller. The Library checks first, and reports the expected
// refusals ("that copy is out") as values.
class Copy {
public:
    Copy(Barcode barcode, Isbn isbn);  // a new copy starts on the shelf

    const Barcode& barcode() const { return barcode_; }
    const Isbn& isbn() const { return isbn_; }
    const CopyStatus& status() const { return status_; }

    // From OnShelf, or from OnHoldShelf for this member.
    void lend(MemberId member, Date due);
    // From OnLoan; counts the renewal.
    void renew(Date new_due);
    // From OnLoan to OnShelf. Returns the loan that ended, for the fine.
    OnLoan take_back();
    // From OnShelf.
    void set_aside(MemberId member, Date until);
    // From OnHoldShelf to OnShelf.
    void reshelve();

private:
    Barcode barcode_;
    Isbn isbn_;
    CopyStatus status_ = OnShelf{};
};
// [/snippet:copy]

}  // namespace library
