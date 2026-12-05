// CPP-15 example: the smallest possible test. CTest treats exit code 0 as
// a pass and anything else as a failure. (The testing lesson replaces this
// with a small test harness.)
#include "fines.hpp"

#include <iostream>

int main() {
    int failures = 0;
    if (lld::build::late_fee_cents(0) != 0) ++failures;
    if (lld::build::late_fee_cents(-2) != 0) ++failures;
    if (lld::build::late_fee_cents(4) != 100) ++failures;
    if (lld::build::format_cents(1205) != "$12.05") ++failures;
    if (failures != 0) std::cerr << failures << " check(s) failed\n";
    return failures == 0 ? 0 : 1;
}
