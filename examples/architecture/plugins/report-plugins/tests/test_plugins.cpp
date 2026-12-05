#include <memory>
#include <string>

#include "lld_test.hpp"
#include "plugins.hpp"

namespace {

report_api::Roster sample(std::string title) {
    return {"CS101", std::move(title), 2, {{"S1", "seated"}, {"S3", "waiting 1"}}};
}

}  // namespace

// [snippet:plugin-tests]
// A plugin is tested through its API alone: no host, no domain.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// if the two are not equal, and prints both. They come from the site's
// small test header, lld_test.hpp. sample(title), defined above, builds
// a Roster for CS101 with two seats, S1 seated and S3 "waiting 1".

// Sets up: a title with a comma and two quotes. Proves: the title is
// wrapped in quotes and each inner quote is doubled, on every line.
LLD_TEST(csv_quotes_a_field_with_a_comma_or_a_quote) {
    // Call the entry point, then its factory at once: `csv` is the
    // std::unique_ptr that owns the new CsvReport for the whole test.
    const auto csv = plugins::csv_report().create();
    // The expected text is three string literals in a row, which C++
    // joins into one. Inside them, \" is a quote character.
    LLD_CHECK_EQ(csv->render(sample("Design, \"Part 1\"")),
                 std::string{"course,title,student,place\n"
                             "CS101,\"Design, \"\"Part 1\"\"\",S1,seated\n"
                             "CS101,\"Design, \"\"Part 1\"\"\",S3,waiting 1\n"});
}

// Proves: each entry point reports the version the registry will check.
// Only the PluginInfo is read; no plugin object is created.
LLD_TEST(each_plugin_declares_the_version_it_was_built_against) {
    LLD_CHECK_EQ(plugins::text_report().api_version, 2);
    LLD_CHECK_EQ(plugins::csv_report().api_version, 2);
    LLD_CHECK_EQ(plugins::markdown_report().api_version, 1);
}

// Sets up: one version 2 plugin (csv) and one version 1 plugin
// (markdown). Proves: the same dynamic_cast the host uses finds the
// extension on the first and gives nullptr for the second.
LLD_TEST(only_version_2_plugins_report_a_file_extension) {
    const auto csv = plugins::csv_report().create();
    const auto markdown = plugins::markdown_report().create();
    // .get() lends the raw pointer; the unique_ptr still owns the object.
    const auto* csv_extension = dynamic_cast<const report_api::HasFileExtension*>(csv.get());
    LLD_CHECK(csv_extension != nullptr);
    LLD_CHECK_EQ(std::string{csv_extension->file_extension()}, std::string{".csv"});
    LLD_CHECK(dynamic_cast<const report_api::HasFileExtension*>(markdown.get()) == nullptr);
}
// [/snippet:plugin-tests]
