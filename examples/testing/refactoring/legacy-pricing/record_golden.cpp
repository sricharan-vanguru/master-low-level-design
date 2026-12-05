// Prints the golden-master lines for one version, to record a golden
// file, as in: record_golden v1 > tests/golden_quotes.txt
// A recording is checked by reading it before it is trusted.
#include "golden.hpp"
#include "v1/pricing.hpp"
#include "v2/pricing.hpp"
#include "v3/pricing.hpp"
#include "v4/pricing.hpp"
#include "v5/pricing.hpp"

#include <cstdio>
#include <cstring>

int main(int argc, char** argv) {
    pricing_testing::QuoteFunction quote = nullptr;
    if (argc == 2 && std::strcmp(argv[1], "v1") == 0) quote = v1::quote;
    if (argc == 2 && std::strcmp(argv[1], "v2") == 0) quote = v2::quote;
    if (argc == 2 && std::strcmp(argv[1], "v3") == 0) quote = v3::quote;
    if (argc == 2 && std::strcmp(argv[1], "v4") == 0) quote = v4::quote;
    if (argc == 2 && std::strcmp(argv[1], "v5") == 0) quote = v5::quote;
    if (quote == nullptr) {
        std::fprintf(stderr, "usage: record_golden v1|v2|v3|v4|v5\n");
        return 2;
    }
    for (const std::string& line : pricing_testing::quote_lines(quote)) {
        std::printf("%s\n", line.c_str());
    }
}
