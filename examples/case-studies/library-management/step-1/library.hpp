// The library's rules: lending, renewing, returning, holds, and fines.
// It owns no data; every title, copy, and member is read from and saved
// to the repositories it is given.
#pragma once

#include "copy.hpp"
#include "member.hpp"
#include "repositories.hpp"
#include "title.hpp"
#include "types.hpp"

#include <optional>
#include <string>
#include <vector>

namespace library {

// [snippet:outcome]
// Everything a desk can be told. Refusals are normal events at a
// library, so they are values; exceptions are kept for bugs and for
// staff setup mistakes.
// Each function that a desk calls returns one of these (check_in returns
// one inside its CheckIn result), and `ok` is the only one that means
// something changed. Every other value is a refusal that changed
// nothing, named so the desk can tell the member why. Where a value
// belongs to one function, its comment starts with that function's job.
enum class Outcome {
    ok,
    unknown_member,
    unknown_copy,
    unknown_title,
    fines_owed,        // the member owes at least the blocking amount
    loan_limit,        // the member already has the most loans allowed
    on_loan,           // check out: the copy is out with someone
    held_for_another,  // check out: the copy is set aside for another member
    not_your_loan,     // renew: the copy is not on loan to this member
    overdue,           // renew: bring it back first
    renewal_limit,     // renew: renewed the most times allowed
    holds_waiting,     // renew: someone is waiting for the title
    not_on_loan,       // check in: the copy was not out
    copy_on_shelf,     // hold: a copy is on the shelf, borrow that
    has_a_copy,        // hold: the member has a copy, on loan or set aside
    already_held,      // hold: this member already waits for the title
    hold_taken,        // hold: another member already waits for the title
    no_hold,           // cancel: this member has no hold on the title
    bad_amount,        // pay: not between 0.01 and what is owed
};
// [/snippet:outcome]

// [snippet:policy]
// The client's numbers, kept together as data instead of being scattered
// through the rules. Each field has a default (`= 21` and so on), so
// Policy{} is the branch's policy; a caller can change one number, such as
// `Policy p; p.max_loans = 1;`. Money is in cents: 25 is 0.25, 1000 is 10.00.
struct Policy {
    int loan_days = 21;           // a loan, or a renewal, runs this many days
    int max_loans = 5;            // copies one member may have out at once
    int max_renewals = 2;         // renewals allowed per loan
    int hold_days = 3;            // days to collect a copy set aside
    Cents fine_per_day = 25;      // for each day after the due date
    Cents fine_cap = 1000;        // most one late loan can cost
    Cents blocking_fines = 500;   // owing this much stops borrowing
};
// [/snippet:policy]

struct CheckIn {
    Outcome outcome = Outcome::ok;
    Cents fine = 0;
    std::optional<MemberId> set_aside_for;  // the copy goes to the hold shelf
};

// [snippet:library]
class Library {
public:
    Library(TitleRepository& titles, CopyRepository& copies, MemberRepository& members,
            Policy policy = {});

    // Staff setup. A duplicate or an unknown title is a mistake: throws
    // std::invalid_argument.
    void add_title(const Isbn& isbn, std::string name, std::string author);
    void add_copy(const Barcode& barcode, const Isbn& isbn, Date today);
    void add_member(MemberId id, std::string name);

    Outcome check_out(MemberId member, const Barcode& barcode, Date today);
    Outcome renew(MemberId member, const Barcode& barcode, Date today);
    CheckIn check_in(const Barcode& barcode, Date today);
    Outcome place_hold(MemberId member, const Isbn& isbn);
    Outcome cancel_hold(MemberId member, const Isbn& isbn, Date today);
    // The morning job: copies not collected in time go to the next
    // member or back to the shelf. Returns the copies that moved.
    std::vector<Barcode> expire_holds(Date today);
    Outcome pay(MemberId member, Cents amount);

    std::vector<Copy> loans_of(MemberId member) const;

private:
    // A copy that has just come free goes to the member waiting for its
    // title, if there is one; otherwise it stays on the shelf.
    std::optional<MemberId> route(Copy& copy, Title& title, Date today) const;

    TitleRepository& titles_;    // not owned
    CopyRepository& copies_;     // not owned
    MemberRepository& members_;  // not owned
    Policy policy_;
};
// [/snippet:library]

}  // namespace library
