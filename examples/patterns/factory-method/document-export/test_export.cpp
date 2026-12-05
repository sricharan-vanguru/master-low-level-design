#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "before.hpp"
#include "classic.hpp"
#include "document.hpp"
#include "export_file.hpp"
#include "exporters.hpp"
#include "lld_test.hpp"
#include "make_exporter.hpp"
#include "registry.hpp"

namespace {
const Document sample{"Plan", {{"Goals", {"Ship it."}}}};

bool starts_with(const std::string& text, const std::string& prefix) {
    return text.rfind(prefix, 0) == 0;
}

// A fake product, so a test can see which maker ran.
class FakeExporter final : public Exporter {
public:
    std::string render(const Document& document) const override {
        return "fake:" + document.title;
    }
};
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.
//
// `sample` (defined earlier in this file) is a document titled "Plan"
// with one section, "Goals", holding one paragraph, "Ship it.".
// starts_with(text, prefix) is a small helper: true if `text` begins
// with `prefix`. Only the start of each output is checked, because the
// start is enough to tell the three formats apart.
//
// Two copies of the same choice, and they have drifted apart. This test
// records today's behaviour, wrong parts included: the same request,
// "HTML", gives HTML on the command line and plain text in the dialog.
LLD_TEST(before_the_two_places_that_create_exporters_disagree) {
    const std::string from_command_line = before::export_for_command_line(sample, "html");
    const std::string from_dialog = before::export_for_save_dialog(sample, "plan.html");
    LLD_CHECK(starts_with(from_command_line, "<h1>Plan</h1>"));
    // Text output: the title, then a line of '=' as long as the title.
    LLD_CHECK(starts_with(from_dialog, "Plan\n===="));  // saved as plain text
    // And the other way round: the dialog knows "markdown", the command
    // line does not.
    LLD_CHECK(starts_with(before::export_for_save_dialog(sample, "plan.markdown"), "# Plan"));
    LLD_CHECK_THROWS(before::export_for_command_line(sample, "markdown"), std::invalid_argument);
}
// [/snippet:before-tests]

// [snippet:tests]
// static_assert checks a condition while the program is compiled: if it
// is false, the build fails. std::is_abstract_v<Exporter> is true because
// render is pure virtual, so no plain Exporter can be created. Exporter's
// copy assignment is protected, so outside code cannot assign one
// Exporter over another and std::is_copy_assignable_v is false.
static_assert(std::is_abstract_v<Exporter>);
static_assert(!std::is_copy_assignable_v<Exporter>);  // no slicing assignment through a base

// Form 1. Each name gives the right class, recognised by the start of
// its output, and an unknown name throws. make_exporter(...)->render(...)
// creates a temporary exporter, uses it, and destroys it in one line.
LLD_TEST(the_factory_function_makes_the_exporter_for_each_format) {
    LLD_CHECK(starts_with(make_exporter("txt")->render(sample), "Plan\n===="));
    LLD_CHECK(starts_with(make_exporter("md")->render(sample), "# Plan"));
    LLD_CHECK(starts_with(make_exporter("html")->render(sample), "<h1>Plan</h1>"));
    LLD_CHECK_THROWS(make_exporter("pdf"), std::invalid_argument);
}

// Form 2 against form 1: for every format in the registry, both give
// exactly the same text, and there are exactly three formats.
// LLD_CHECK_EQ(actual, expected) fails unless the two are equal, and on
// failure prints both values. std::size_t{3} makes the 3 the same type as
// size() returns, so the comparison is between two values of one type.
LLD_TEST(the_registry_and_the_factory_function_agree_on_the_standard_formats) {
    const ExporterRegistry registry = standard_exporters();
    for (const std::string& format : registry.formats()) {
        LLD_CHECK_EQ(registry.make(format)->render(sample),
                     make_exporter(format)->render(sample));
    }
    LLD_CHECK_EQ(registry.formats().size(), std::size_t{3});
}

// FR-2: the two callers cannot disagree any more. For each format, the
// dialog's path with "out/plan.<format>" gives the same text as the
// command line's path with the bare format name.
LLD_TEST(the_command_line_and_the_file_name_now_give_the_same_result) {
    const ExporterRegistry registry = standard_exporters();
    for (const std::string& format : registry.formats()) {
        LLD_CHECK_EQ(export_to_file_name(registry, sample, "out/plan." + format),
                     export_as(registry, sample, format));
    }
}

// FR-3: an unknown format is refused, and the message is checked word
// for word. The try/catch keeps the message so it can be compared; if
// nothing were thrown, `message` would stay empty and the check would
// fail. "README" has no extension, so it asks for format "" and throws.
LLD_TEST(an_unknown_format_is_an_error_that_names_the_supported_ones) {
    const ExporterRegistry registry = standard_exporters();
    std::string message;
    try {
        export_to_file_name(registry, sample, "plan.pdf");
    } catch (const std::invalid_argument& error) {
        message = error.what();
    }
    LLD_CHECK_EQ(message, std::string{"unknown format 'pdf'; supported: html, md, txt"});
    LLD_CHECK_THROWS(export_to_file_name(registry, sample, "README"), std::invalid_argument);
}

// The edge cases of extension_of: a folder in front, two dots (the last
// one counts), a dot only in the folder name, and a leading dot. The
// string_view results are copied into std::string so LLD_CHECK_EQ can
// compare and print them.
LLD_TEST(extension_of_reads_only_the_last_part_of_the_name) {
    LLD_CHECK_EQ(std::string{extension_of("notes/report.md")}, std::string{"md"});
    LLD_CHECK_EQ(std::string{extension_of("backup.tar.gz")}, std::string{"gz"});
    LLD_CHECK_EQ(std::string{extension_of("v1.2/README")}, std::string{""});
    LLD_CHECK_EQ(std::string{extension_of(".profile")}, std::string{""});
}

// FR-4 and NFR-1: a test adds its own format to its own registry.
// FakeExporter (defined earlier in this file) renders "fake:" followed by
// the title, so the result shows that the fake's maker ran.
LLD_TEST(code_outside_the_registry_can_add_a_format) {
    ExporterRegistry registry = standard_exporters();
    registry.add("fake", [] { return std::make_unique<FakeExporter>(); });
    LLD_CHECK_EQ(export_as(registry, sample, "fake"), std::string{"fake:Plan"});
    LLD_CHECK_EQ(registry.formats().size(), std::size_t{4});
}

// Each kind of bad row is refused. In order: a name that is already
// taken ("md"), an empty name, and an empty maker (nullptr makes an empty
// std::function). The last maker is accepted by add, because it is a real
// function, but it returns an empty unique_ptr, so make refuses it.
LLD_TEST(the_registry_refuses_bad_registrations) {
    ExporterRegistry registry = standard_exporters();
    LLD_CHECK_THROWS(registry.add("md", [] { return std::make_unique<FakeExporter>(); }),
                     std::invalid_argument);
    LLD_CHECK_THROWS(registry.add("", [] { return std::make_unique<FakeExporter>(); }),
                     std::invalid_argument);
    LLD_CHECK_THROWS(registry.add("none", nullptr), std::invalid_argument);
    registry.add("broken", [] { return std::unique_ptr<Exporter>{}; });
    LLD_CHECK_THROWS(registry.make("broken"), std::invalid_argument);
}

// Asking twice for "md" gives two separate objects: get() returns the
// address each unique_ptr holds, and the addresses differ. The registry
// hands out new exporters; it does not share one.
LLD_TEST(each_call_makes_a_new_exporter_owned_by_the_caller) {
    const ExporterRegistry registry = standard_exporters();
    const std::unique_ptr<Exporter> first = registry.make("md");
    const std::unique_ptr<Exporter> second = registry.make("md");
    LLD_CHECK(first.get() != second.get());
}

// Every character the HTML exporter escapes is used: & in the title, < and
// > in the heading, and two double quotes in the paragraph (each written \"
// inside a C++ string literal). HtmlExporter{} creates a temporary exporter directly,
// with no factory, which is fine in a test of that one class.
LLD_TEST(html_export_escapes_special_characters) {
    const Document tricky{"A & B", {{"<script>", {"say \"hi\""}}}};
    LLD_CHECK_EQ(HtmlExporter{}.render(tricky),
                 std::string{"<h1>A &amp; B</h1>\n<h2>&lt;script&gt;</h2>\n"
                             "<p>say &quot;hi&quot;</p>\n"});
}

// Form 3. Each writer ends its output with the added section in its own
// format (ends_with is a C++20 std::string function), and afterwards
// `sample` still has its one section: write changed only its copy.
LLD_TEST(the_classic_writer_adds_its_section_without_changing_the_document) {
    const MarkdownReportWriter markdown;
    const HtmlReportWriter html;
    const std::string text = markdown.write(sample, "Sam");
    LLD_CHECK(text.ends_with("## About this report\n\nWritten by Sam.\n"));
    LLD_CHECK(html.write(sample, "Sam").ends_with("<p>Written by Sam.</p>\n"));
    LLD_CHECK_EQ(sample.sections.size(), std::size_t{1});
}
// [/snippet:tests]
