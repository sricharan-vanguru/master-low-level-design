// Three splits of a shared bill, printed in whole units and cents.

#include "split.hpp"

#include <cstdio>
#include <vector>

namespace {

void print(const char* what, money::Cents total, const std::vector<money::Cents>& parts) {
    std::printf("%s, %lld.%02lld:", what, static_cast<long long>(total / 100),
                static_cast<long long>(total % 100));
    for (const money::Cents part : parts) {
        std::printf(" %lld.%02lld", static_cast<long long>(part / 100),
                    static_cast<long long>(part % 100));
    }
    std::printf("\n");
}

}  // namespace

int main() {
    print("dinner for three, split equally", 10000, money::split_equally(10000, 3));
    print("a cabin, by nights stayed (2, 3, 3)", 50000, money::split(50000, {2, 3, 3}));
    print("a taxi, by kilometres (4, 7, 11)", 3301, money::split(3301, {4, 7, 11}));
}
