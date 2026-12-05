#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "before.hpp"
#include "commands.hpp"
#include "editor.hpp"
#include "function_form.hpp"

namespace {
void show(const Editor& editor) {
    std::cout << "  text: \"" << editor.text() << "\"\n";
}
}  // namespace

int main() {
    // [snippet:usage]
    // The client creates each command with std::make_unique and hands it
    // straight to run, which becomes its owner. The text after each step:
    // "Helo world", "Hello world", "Hello", "Hello, team. Thanks, team".
    Editor editor;
    editor.run(std::make_unique<InsertText>(0, "Helo world"));
    editor.run(std::make_unique<InsertText>(3, "l"));  // fix the typo
    editor.run(std::make_unique<EraseText>(5, 6));     // remove " world"
    editor.run(std::make_unique<InsertText>(5, ", team. Thanks, team"));
    std::cout << "after four edits:\n";
    show(editor);

    // The text has 25 characters, so position 40 is past the end:
    // TextBuffer::erase throws std::out_of_range, run lets it pass, and the
    // command is destroyed without being kept. The text is unchanged.
    try {
        editor.run(std::make_unique<EraseText>(40, 1));
    } catch (const std::out_of_range& error) {
        std::cout << "refused: " << error.what() << '\n';
    }

    // replace_all reads the current text to find the matches (at 7 and 21)
    // and returns one group; run applies it as a single step.
    editor.run(replace_all(editor.text(), "team", "crew"));
    std::cout << "after replace all:\n";
    show(editor);
    std::cout << "history:\n";
    for (const std::string& line : editor.history()) {
        std::cout << "  " << line << '\n';
    }

    // The first undo reverses the whole group (both words); the second
    // removes ", team. Thanks, team". undo returns false once nothing is
    // left, which ends the while loop after the remaining three steps.
    std::cout << "undo twice:\n";
    editor.undo();
    show(editor);
    editor.undo();
    show(editor);
    int undone = 0;
    while (editor.undo()) {
        ++undone;
    }
    std::cout << "undid " << undone << " more; nothing left to undo\n";
    show(editor);
    // [/snippet:usage]

    // [snippet:function-usage]
    // The std::function form of the same idea. The erase's apply lambda
    // saves " world" in the shared string; the undo lambda reads it back.
    fn::Editor light;
    light.run(fn::insert_text(0, "Hello world"));
    light.run(fn::erase_text(5, 6));
    std::cout << "function form: \"" << light.text() << "\"";
    light.undo();
    std::cout << ", after undo: \"" << light.text() << "\"\n";
    // [/snippet:function-usage]

    // [snippet:snapshot-cost]
    // 100 one-character edits to a 20,000-character document.
    // Both editors get the same edits. std::string(20'000, 'x') is 20,000
    // copies of 'x'; the ' in 20'000 only makes the number easier to read.
    // The snapshot editor copies the whole text before each insert: 20,000
    // characters, then 20,001, ..., then 20,099, which adds up to 2,004,950.
    // The command editor keeps 100 InsertText commands of one "y" each.
    // Both stay within the default limit of 100 steps, so nothing is dropped.
    before::Editor snapshots{std::string(20'000, 'x')};
    Editor commands{std::string(20'000, 'x')};
    for (std::size_t i = 0; i < 100; ++i) {
        snapshots.insert(i, "y");
        commands.run(std::make_unique<InsertText>(i, "y"));
    }
    std::cout << "snapshot history holds " << snapshots.saved_characters()
              << " characters of text\n";
    std::cout << "command history holds " << commands.history().size()
              << " edits of 1 character each\n";
    // ?: picks "yes" if the two texts are equal, otherwise "no".
    std::cout << "same text: " << (snapshots.text() == commands.text() ? "yes" : "no") << '\n';
    // [/snippet:snapshot-cost]
}
