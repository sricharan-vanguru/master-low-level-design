// MOD-10 example: the status of one library loan, written from a state
// diagram as an enum and one switch per event.
//
// Ownership: a Loan is a small value; it owns nothing.
// Thread safety: none; use from one thread.
#pragma once

#include <cstdint>
#include <string_view>

namespace lld::modeling::state {

// [snippet:status]
// The four states of the diagram, and nothing else: a LoanStatus variable
// holds exactly one of them at a time. A new loan starts on_loan; returned
// is final.
enum class LoanStatus { on_loan, overdue, lost, returned };

// The state's name as text, such as "on loan", for printing.
[[nodiscard]] std::string_view to_string(LoanStatus status) noexcept;
// [/snippet:status]

// [snippet:loan]
// Every event function returns true if the state diagram has a transition
// for it in the current state and its guard is true. Otherwise it returns
// false and changes nothing.
//
// One loan's status, plus the data the events use: the due day, how many
// renewals so far, and the fine. Days are plain day numbers (day 20, day 48).
// [[nodiscard]] on each event: the compiler warns if a caller ignores
// whether the event was accepted.
class Loan {
public:
    // The rules, as named constants shared by every Loan (static) and fixed
    // when the program is compiled (constexpr).
    static constexpr int renewal_days = 14;
    static constexpr int max_renewals = 2;
    static constexpr std::int64_t fine_per_day_cents = 20;

    // A new loan is on loan, due on `due_day`, with no renewals and no fine.
    explicit Loan(int due_day) noexcept : due_day_(due_day) {}

    // on loan, fewer than 2 renewals: one more renewal, due 14 days later
    [[nodiscard]] bool renew();
    // on loan, past the due day: becomes overdue
    // (On the due day itself the loan is not late yet.)
    [[nodiscard]] bool end_of_day(int today);
    // on loan or overdue: becomes lost
    [[nodiscard]] bool report_lost();
    // not yet returned: returned, fined if late
    // (20 cents for each day after the due day.)
    [[nodiscard]] bool give_back(int today);

    [[nodiscard]] LoanStatus status() const noexcept { return status_; }
    [[nodiscard]] int due_day() const noexcept { return due_day_; }
    [[nodiscard]] int renewals() const noexcept { return renewals_; }
    [[nodiscard]] std::int64_t fine_cents() const noexcept { return fine_cents_; }

private:
    // The one variable that holds the state. Private, with no setter, so
    // only the four event functions can change it.
    LoanStatus status_ = LoanStatus::on_loan;
    int due_day_;
    int renewals_ = 0;
    std::int64_t fine_cents_ = 0;
};
// [/snippet:loan]

}  // namespace lld::modeling::state
