// CPP-15 example: a program that uses the library through its header.
//
// Ownership: values only. Thread safety: single-threaded.
#include "fines.hpp"

#include <iostream>

int main() {
    // Loops over the three values in the brace list. The functions are
    // called by their full names, namespace included: lld::build::format_cents.
    // For 3 days: late_fee_cents(3) is 75, and format_cents(75) is "$0.75".
    for (const int days : {0, 3, 12}) {
        std::cout << days << " days late: "
                  << lld::build::format_cents(lld::build::late_fee_cents(days)) << '\n';
    }
}
