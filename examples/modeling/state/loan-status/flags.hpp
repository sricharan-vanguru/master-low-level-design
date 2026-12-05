// MOD-10 example: the same loan status as three independent flags. Compiled
// by the tests to show that it allows states the diagram does not have; not
// used by Loan.
#pragma once

namespace lld::modeling::state {

// [snippet:flags]
// A loan's status as three separate yes/no fields. Each can be set on its
// own, so nothing stops a loan from being "lost" and "returned" at once.
struct LoanFlags {
    bool overdue = false;
    bool lost = false;
    bool returned = false;
};
// 2 x 2 x 2 = 8 combinations, but the loan has only 4 states. Which of
// {overdue, lost}, {lost, returned}, or all three at once mean anything?
// [/snippet:flags]

}  // namespace lld::modeling::state
