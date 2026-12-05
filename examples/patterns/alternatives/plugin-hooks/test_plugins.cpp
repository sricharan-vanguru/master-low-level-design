#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "cleanup.hpp"
#include "document.hpp"
#include "editor.hpp"
#include "lld_test.hpp"
#include "saved_versions.hpp"

// [snippet:tests]
LLD_TEST(line_edits_trim_expand_and_collapse) {
    std::string line = "a\tb \t";
    trim_trailing(line);
    LLD_CHECK_EQ(line, std::string{"a\tb"});
    expand_tabs(line, 4);
    LLD_CHECK_EQ(line, std::string{"a   b"});  // the tab reaches column 4
    std::string spaces = "  ";
    trim_trailing(spaces);
    LLD_CHECK_EQ(spaces, std::string{});
    LLD_CHECK_THROWS(expand_tabs(line, 0), std::invalid_argument);

    std::vector<std::string> lines{"a", "", " ", "\t", "b", ""};
    collapse_blank_lines(lines);
    LLD_CHECK((lines == std::vector<std::string>{"a", "", "b", ""}));
}

LLD_TEST(cleanup_rules_are_values_that_round_trip) {
    for (const std::string setting : {"trim", "tabs:1", "tabs:8", "collapse-blank"}) {
        LLD_CHECK_EQ(describe(parse_cleanup(setting)), setting);
    }
    LLD_CHECK((parse_cleanup("tabs:2") == Cleanup{ExpandTabs{2}}));
    LLD_CHECK((parse_cleanup("tabs:2") != Cleanup{ExpandTabs{4}}));
    LLD_CHECK((parse_cleanup("trim") != Cleanup{CollapseBlankLines{}}));
    for (const std::string bad : {"", "TRIM", "trim ", "tabs:", "tabs:0", "tabs:9", "tabs:12"}) {
        LLD_CHECK_THROWS(parse_cleanup(bad), std::invalid_argument);
    }
}

LLD_TEST(apply_runs_the_rule_it_holds) {
    Document document{"d", {"x\t ", "", "", "\ty"}};
    apply(TrimTrailing{}, document);
    LLD_CHECK((document.lines == std::vector<std::string>{"x", "", "", "\ty"}));
    apply(ExpandTabs{3}, document);
    LLD_CHECK_EQ(document.lines.back(), std::string{"   y"});
    apply(CollapseBlankLines{}, document);
    LLD_CHECK_EQ(document.lines.size(), std::size_t{3});
    LLD_CHECK_THROWS(apply(ExpandTabs{0}, document), std::invalid_argument);
    Document empty;
    LLD_CHECK_THROWS(apply(ExpandTabs{0}, empty), std::invalid_argument);  // refused with no lines too
}

LLD_TEST(editor_runs_hooks_in_order_on_a_copy) {
    std::vector<std::string> calls;
    std::string seen_text;
    Editor editor;
    editor.before_save([&calls](Document& document) {
        calls.push_back("first");
        document.lines.push_back("added");
    });
    editor.before_save([&calls](Document&) { calls.push_back("second"); });
    editor.after_save([&](const Document& document, const std::string& text) {
        calls.push_back("after " + std::to_string(document.lines.size()));
        seen_text = text;
    });
    const Document original{"d", {"one"}};
    const std::string saved = editor.save(original);
    LLD_CHECK((calls == std::vector<std::string>{"first", "second", "after 2"}));
    LLD_CHECK_EQ(saved, std::string{"one\nadded\n"});
    LLD_CHECK_EQ(seen_text, saved);
    LLD_CHECK_EQ(original.lines.size(), std::size_t{1});  // the caller's document is unchanged
}

LLD_TEST(editor_refuses_empty_hooks_and_changes_during_save) {
    Editor editor;
    LLD_CHECK_THROWS(editor.before_save(Editor::BeforeSave{}), std::invalid_argument);
    LLD_CHECK_THROWS(editor.after_save(Editor::AfterSave{}), std::invalid_argument);

    bool add_during_save = true;
    editor.before_save([&](Document&) {
        if (add_during_save) {
            editor.after_save([](const Document&, const std::string&) {});
        }
    });
    LLD_CHECK_THROWS(editor.save(Document{}), std::logic_error);
    add_during_save = false;
    LLD_CHECK_EQ(editor.save(Document{"d", {"ok"}}), std::string{"ok\n"});  // usable again

    Editor nested;
    nested.after_save([&nested](const Document& document, const std::string&) { nested.save(document); });
    LLD_CHECK_THROWS(nested.save(Document{}), std::logic_error);
}

LLD_TEST(saved_versions_keep_their_limit) {
    SavedVersions versions{2};
    LLD_CHECK_THROWS(versions.latest(), std::out_of_range);
    versions.add("a");
    versions.add("b");
    versions.add("c");
    LLD_CHECK_EQ(versions.size(), std::size_t{2});
    LLD_CHECK_EQ(versions.at(0), std::string{"b"});
    LLD_CHECK_EQ(versions.latest(), std::string{"c"});
    LLD_CHECK_THROWS(versions.at(2), std::out_of_range);
    LLD_CHECK_THROWS(SavedVersions{0}, std::invalid_argument);
}
// [/snippet:tests]

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) fails if
// the two values differ, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from the
// site's small test header, lld_test.hpp.

// Proves the inherited std::vector functions get around the limit. With a
// limit of 2, two adds fill it; push_back, inherited from std::vector,
// makes the size 3. From then on add only drops the oldest when the size
// equals 2, which it never will again, so the next add makes the size 4.
LLD_TEST(before_versions_let_the_inherited_functions_break_the_limit) {
    before::SavedVersions versions{2};
    versions.add("a");
    versions.add("b");
    versions.push_back("c");  // compiles: push_back is inherited
    LLD_CHECK_EQ(versions.size(), std::size_t{3});
    versions.add("d");  // size is no longer equal to the limit, so nothing is dropped
        LLD_CHECK_EQ(versions.size(), std::size_t{4});
    LLD_CHECK_THROWS(before::SavedVersions{0}, std::invalid_argument);
}

// Sets up the same three cleanups in both designs and proves they write
// the same text. The document has trailing spaces, tabs, two blank lines
// in a row (the second is only spaces), and a tab inside a line. It also
// checks that both designs refuse bad input: a null plugin and a tab
// width of 0.
LLD_TEST(the_two_designs_save_the_same_text) {
    const Document notes{"n", {"\tbuy milk  ", "", "  ", "call ana\t", "x\ty"}};

    before::Editor old_editor;
    old_editor.add(std::make_unique<before::TrimPlugin>());
    old_editor.add(std::make_unique<before::ExpandTabsPlugin>(2));
    old_editor.add(std::make_unique<before::CollapseBlankLinesPlugin>());
    LLD_CHECK_THROWS(old_editor.add(nullptr), std::invalid_argument);
    LLD_CHECK_THROWS(before::ExpandTabsPlugin{0}, std::invalid_argument);

    // The hook design: each setting is parsed into a rule, and the lambda
    // keeps its own copy of the rule ([rule = ...] makes a new captured
    // variable from that expression).
    Editor editor;
    for (const std::string setting : {"trim", "tabs:2", "collapse-blank"}) {
        editor.before_save([rule = parse_cleanup(setting)](Document& document) { apply(rule, document); });
    }
    LLD_CHECK_EQ(old_editor.save(notes), editor.save(notes));

    // TrimAndCountPlugin trims and counts; the hook design adds two hooks.
    // `counter` is a reference to the plugin, taken before the unique_ptr
    // is moved into the editor. Moving hands over ownership but does not
    // move the plugin object itself, so the reference stays valid for as
    // long as counting_editor keeps the plugin alive.
    before::Editor counting_editor;
    auto plugin = std::make_unique<before::TrimAndCountPlugin>();
    const before::TrimAndCountPlugin& counter = *plugin;
    counting_editor.add(std::move(plugin));
    // save's returned text is not needed here, only the count it leaves.
    // Trimming removes no words, so the count matches the original notes.
    counting_editor.save(notes);
    LLD_CHECK_EQ(counter.words(), word_count(notes));
}
// [/snippet:before-tests]
