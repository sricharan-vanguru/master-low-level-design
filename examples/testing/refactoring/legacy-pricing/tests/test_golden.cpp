// The golden-master tests: every refactoring step must print exactly the
// lines recorded from step 1, the first version that could be tested.
// Step 5 changes behaviour on purpose, so it has its own recording.

#include "golden.hpp"
#include "v1/pricing.hpp"
#include "v2/pricing.hpp"
#include "v3/pricing.hpp"
#include "v4/pricing.hpp"
#include "v5/pricing.hpp"

#include <lld_test.hpp>

#include <cstddef>
#include <string>
#include <vector>

#ifndef GOLDEN_DIR
#error "GOLDEN_DIR must name the directory of the recorded files"
#endif

using pricing_testing::quote_lines;
using pricing_testing::QuoteFunction;
using pricing_testing::read_lines;

// [snippet:golden-check]
namespace {
// Compares every line with the recording, and reports the first three that
// differ, with their line numbers, so a failure says which inputs changed.
// LLD_CHECK_EQ(a, b) and report_failure (lld_test.hpp) log a failure and go on.
void check_against_recording(QuoteFunction quote, const std::string& file) {
    const std::vector<std::string> actual = quote_lines(quote);  // what this version prints
    const std::vector<std::string> recorded = read_lines(std::string(GOLDEN_DIR) + "/" + file);
    LLD_CHECK_EQ(actual.size(), recorded.size());  // as many lines as recorded?
    std::size_t differing = 0;  // how many lines do not match
    for (std::size_t i = 0; i < actual.size() && i < recorded.size(); ++i) {  // in range of both
        if (actual[i] == recorded[i]) continue;  // same: on to the next line
        if (++differing <= 3) {  // count it; print only the first three
            lld::test::report_failure(__FILE__, __LINE__,  // file and line of this call
                                      file + " line " + std::to_string(i + 1) + ": got \"" +
                                          actual[i] + "\", recorded \"" + recorded[i] + "\"");
        }
    }
    LLD_CHECK_EQ(differing, std::size_t{0});  // the verdict: no line may differ
}

}  // namespace

// LLD_TEST(name) { ... } defines one test, which the site's small test
// runner finds and runs; a test passes if none of its checks failed.
//
// Steps 1 to 4 are refactorings, so each must print exactly the lines
// recorded from step 1. Passing v1::quote as a QuoteFunction picks the
// seven-argument overload, the one whose parameters match that pointer type.
LLD_TEST(every_refactoring_step_prints_what_step_1_printed) {
    check_against_recording(v1::quote, "golden_quotes.txt");
    check_against_recording(v2::quote, "golden_quotes.txt");
    check_against_recording(v3::quote, "golden_quotes.txt");
    check_against_recording(v4::quote, "golden_quotes.txt");
}

// Step 5 changes behaviour on purpose, so it is compared with its own
// recording, made after its differences from the old one were reviewed.
LLD_TEST(the_zone_fix_changes_only_what_it_was_meant_to) {
    check_against_recording(v5::quote, "golden_quotes_v5.txt");
}
// [/snippet:golden-check]
