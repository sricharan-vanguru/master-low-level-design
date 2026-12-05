#include "lld_test.hpp"

#include <exception>
#include <iostream>

int main() {
    int crashed = 0;
    for (const auto& test : lld::test::registry()) {
        try {
            test.body();
        } catch (const std::exception& error) {
            ++crashed;
            std::cerr << test.name << ": unexpected exception: " << error.what() << '\n';
        } catch (...) {
            ++crashed;
            std::cerr << test.name << ": unexpected non-standard exception\n";
        }
    }
    const int failures = lld::test::failure_count() + crashed;
    std::cout << lld::test::registry().size() << " test(s), " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
