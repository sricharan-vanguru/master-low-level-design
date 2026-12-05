#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "before.hpp"
#include "commands.hpp"
#include "editor.hpp"
#include "function_form.hpp"
#include "lld_test.hpp"

// [snippet:before-tests]
// The snapshot editor is correct; its cost is a whole copy per step.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) records one
// unless the two are equal, and prints both. They come from the site's
// small test header, lld_test.hpp. std::size_t{21} makes the expected value
// the type saved_characters() returns, so the compiler does not warn about
// comparing a signed int with an unsigned size.
// The test makes two edits, checks how much text the history copied, then
// undoes both and checks that the third undo finds nothing.
LLD_TEST(before_snapshots_undo_correctly_but_copy_the_whole_text) {
    before::Editor editor{"0123456789"};
    editor.insert(10, "A");  // saves 10 characters
    editor.erase(0, 1);      // saves 11
    LLD_CHECK_EQ(editor.saved_characters(), std::size_t{21});
    LLD_CHECK(editor.undo());
    LLD_CHECK(editor.undo());
    LLD_CHECK_EQ(editor.text(), std::string{"0123456789"});
    LLD_CHECK(!editor.undo());  // both copies used up: nothing left to undo
}
// [/snippet:before-tests]

// [snippet:tests]
// LLD_TEST, LLD_CHECK, and LLD_CHECK_EQ are explained above the first
// test. LLD_CHECK_THROWS(expression, type) fails unless the expression
// throws an exception of that type.

// Each command is tested alone, on a plain buffer, with no editor.
// Proves that undo exactly reverses apply, for an erase and an insert, and
// that an erase describes the characters it removed.
LLD_TEST(each_command_undoes_exactly_what_it_did) {
    TextBuffer buffer{"Hello world"};
    EraseText erase{5, 6};
    erase.apply(buffer);
    LLD_CHECK_EQ(buffer.text(), std::string{"Hello"});
    LLD_CHECK_EQ(erase.describe(), std::string{"erase \" world\" at 5"});
    erase.undo(buffer);
    LLD_CHECK_EQ(buffer.text(), std::string{"Hello world"});

    InsertText insert{5, ","};
    insert.apply(buffer);
    LLD_CHECK_EQ(buffer.text(), std::string{"Hello, world"});
    insert.undo(buffer);
    LLD_CHECK_EQ(buffer.text(), std::string{"Hello world"});
}

// Three refused runs: an insert past the end of "abc" (4 > 3), an erase of
// 3 characters starting at 1 (only 2 are left), and no command at all.
// Proves that the text, the history, and undo all behave as if none of
// them had been tried.
LLD_TEST(a_refused_edit_changes_nothing_and_is_not_kept) {
    Editor editor{"abc"};
    LLD_CHECK_THROWS(editor.run(std::make_unique<InsertText>(4, "x")), std::out_of_range);
    LLD_CHECK_THROWS(editor.run(std::make_unique<EraseText>(1, 3)), std::out_of_range);
    LLD_CHECK_THROWS(editor.run(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(editor.text(), std::string{"abc"});
    LLD_CHECK(editor.history().empty());
    LLD_CHECK(!editor.undo());
}

// A group whose first edit works ("abc" becomes "abcd") and whose second
// fails (position 9 is past the end). Proves that apply undoes the first
// edit before passing the exception on, so the buffer is back to "abc".
// The vector is moved into the group, which then owns both edits.
LLD_TEST(a_group_is_all_or_nothing) {
    TextBuffer buffer{"abc"};
    std::vector<std::unique_ptr<EditCommand>> edits;
    edits.push_back(std::make_unique<InsertText>(3, "d"));  // fine
    edits.push_back(std::make_unique<EraseText>(9, 1));     // fails
    EditGroup group{"two edits", std::move(edits)};
    LLD_CHECK_THROWS(group.apply(buffer), std::out_of_range);
    LLD_CHECK_EQ(buffer.text(), std::string{"abc"});  // the first edit was undone
}

// "cat" is at 2 and 9; "lion" is one character longer, so this also proves
// that working from the last match back keeps the positions right.
// Proves the whole replacement is one history entry and one undo, and that
// an empty `from` is refused.
LLD_TEST(replace_all_is_one_step_in_the_history) {
    Editor editor{"a cat, a cat, a dog"};
    editor.run(replace_all(editor.text(), "cat", "lion"));
    LLD_CHECK_EQ(editor.text(), std::string{"a lion, a lion, a dog"});
    const std::vector<std::string> history = editor.history();
    LLD_CHECK_EQ(history.size(), std::size_t{1});
    LLD_CHECK_EQ(history.front(), std::string{"replace \"cat\" with \"lion\" (2)"});
    LLD_CHECK(editor.undo());
    LLD_CHECK_EQ(editor.text(), std::string{"a cat, a cat, a dog"});
    LLD_CHECK_THROWS(replace_all("abc", "", "x"), std::invalid_argument);
}

// A limit of 2 and three edits: the first edit ("a") is dropped from the
// history, so only "c" and "b" can be undone and "a" stays in the text.
// Also proves a limit of 0 is refused.
LLD_TEST(the_history_keeps_only_the_newest_steps) {
    Editor editor{"", 2};
    editor.run(std::make_unique<InsertText>(0, "a"));
    editor.run(std::make_unique<InsertText>(1, "b"));
    editor.run(std::make_unique<InsertText>(2, "c"));
    LLD_CHECK(editor.undo());
    LLD_CHECK(editor.undo());
    LLD_CHECK(!editor.undo());  // the first step was dropped
    LLD_CHECK_EQ(editor.text(), std::string{"a"});
    LLD_CHECK_THROWS(Editor("", 0), std::invalid_argument);
}

// The same two edits through both forms give the same text ("Hello!"),
// and two undos take both back to "Hello world". fn::Edit{"empty", {}, {}}
// has empty functions (`{}` makes an empty std::function), which run
// refuses with std::invalid_argument.
LLD_TEST(the_function_form_gives_the_same_text) {
    Editor with_classes{"Hello world"};
    fn::Editor with_functions{"Hello world"};
    with_classes.run(std::make_unique<EraseText>(5, 6));
    with_functions.run(fn::erase_text(5, 6));
    with_classes.run(std::make_unique<InsertText>(5, "!"));
    with_functions.run(fn::insert_text(5, "!"));
    LLD_CHECK_EQ(with_functions.text(), with_classes.text());
    with_classes.undo();
    with_functions.undo();
    with_classes.undo();
    with_functions.undo();
    LLD_CHECK_EQ(with_functions.text(), std::string{"Hello world"});
    LLD_CHECK_THROWS(with_functions.run(fn::Edit{"empty", {}, {}}), std::invalid_argument);
}
// [/snippet:tests]
