#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "cleanup.hpp"
#include "document.hpp"
#include "editor.hpp"
#include "saved_versions.hpp"

namespace {

// Shows line breaks as \n and tabs as \t, so the output shows what changed.
std::string visible(const std::string& text) {
    std::string shown = "\"";
    for (const char c : text) {
        if (c == '\n') {
            shown += "\\n";
        } else if (c == '\t') {
            shown += "\\t";
        } else {
            shown += c;
        }
    }
    return shown + "\"";
}

}  // namespace

int main() {
    // [snippet:usage]
    // Declared before the editor, so they outlive the hooks that refer to them.
    // Local objects are destroyed in reverse order of declaration: of these
    // three, editor (with its hooks) goes first, then versions, then words.
    std::size_t words = 0;
    SavedVersions versions{2};  // keeps the last two saved texts
    Editor editor;

    // The settings file names the cleanup rules; each becomes a value,
    // and each value becomes a hook that owns a copy of it.
    const std::vector<std::string> settings{"trim", "tabs:2", "collapse-blank"};
    std::string names;
    for (const std::string& setting : settings) {
        const Cleanup rule = parse_cleanup(setting);  // throws for an unknown setting
        names += (names.empty() ? "" : ", ") + describe(rule);  // "trim, tabs:2, ..."
        // [rule] copies the rule into the lambda, and the std::function
        // inside the editor keeps that copy. `rule` itself goes away at the
        // end of this pass of the loop; the hook's copy does not.
        editor.before_save([rule](Document& document) { apply(rule, document); });
    }

    // Other extensions are plain lambdas that borrow what they update.
    // [&words] and [&versions] capture by reference: the hooks change the
    // variables above, not copies, which is why those must outlive editor.
    // The unused parameters have no names.
    editor.after_save([&words](const Document& document, const std::string&) { words = word_count(document); });
    editor.after_save([&versions](const Document&, const std::string& text) { versions.add(text); });

    // A tab at the start, trailing spaces, two blank lines in a row (the
    // second holds only spaces), and a trailing tab.
    Document notes{"notes.txt", {"\tbuy milk  ", "", "  ", "call ana\t"}};
    // save takes a copy of notes; the hooks clean the copy, and notes
    // itself keeps its tab, as the output shows.
    const std::string saved = editor.save(notes);
    // [/snippet:usage]

    std::cout << "rules: " << names << '\n';
    std::cout << "saved: " << visible(saved) << '\n';
    std::cout << "the open document still starts " << visible(notes.lines.front()) << '\n';
    std::cout << "words: " << words << '\n';

    notes.lines.push_back("pay rent");
    editor.save(notes);
    notes.lines.push_back("water plants");
    editor.save(notes);
    std::cout << "after three saves, versions kept: " << versions.size() << '\n';
    std::cout << "oldest kept: " << visible(versions.at(0)) << '\n';
    std::cout << "words: " << words << '\n';

    // The class-based design, for comparison: one class per extension.
    before::Editor old_editor;
    old_editor.add(std::make_unique<before::TrimPlugin>());
    old_editor.add(std::make_unique<before::ExpandTabsPlugin>(2));
    old_editor.add(std::make_unique<before::CollapseBlankLinesPlugin>());
    std::cout << "the class-based editor saves the same text: "
              << (old_editor.save(notes) == versions.latest() ? "yes" : "no") << '\n';

    // A bad setting is refused while parsing, before any hook is added.
    try {
        editor.before_save([rule = parse_cleanup("tabs:0")](Document& document) { apply(rule, document); });
    } catch (const std::invalid_argument& error) {
        std::cout << "refused: " << error.what() << '\n';
    }
}
