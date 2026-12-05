#include "cleanup.hpp"

#include <stdexcept>

#include "edit_lines.hpp"

namespace {

// Combines several lambdas into one object with an overloaded operator().
template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};
template <class... Fs>
overloaded(Fs...) -> overloaded<Fs...>;

}  // namespace

// [snippet:cleanup-impl]
// Turns one line of the settings file into a rule. Each `if` tries one
// spelling and returns at once if it matches; returning a struct puts it
// into the Cleanup variant. Anything that reaches the end matched nothing.
Cleanup parse_cleanup(std::string_view setting) {
    if (setting == "trim") {
        return TrimTrailing{};
    }
    if (setting == "collapse-blank") {
        return CollapseBlankLines{};
    }
    constexpr std::string_view tabs = "tabs:";
    if (setting.starts_with(tabs)) {
        // What follows "tabs:". substr on a string_view copies no text: it
        // is a smaller view into the same characters. For "tabs:2" it is "2".
        const std::string_view digits = setting.substr(tabs.size());
        // Exactly one character, from '1' to '8'. So "tabs:0", "tabs:9",
        // "tabs:12", and "tabs:" are all refused.
        if (digits.size() == 1 && digits[0] >= '1' && digits[0] <= '8') {
            // The digit characters '0' to '9' have consecutive codes, so
            // subtracting '0' turns the character '2' into the number 2.
            return ExpandTabs{digits[0] - '0'};
        }
    }
    throw std::invalid_argument{"unknown cleanup setting: " + std::string{setting}};
}

// The reverse of parse_cleanup: the setting text for a rule, so
// describe(parse_cleanup("tabs:2")) is "tabs:2" again. `overloaded`
// (defined above this snippet) joins the three lambdas into one object,
// and std::visit calls the one whose parameter type matches the rule the
// variant holds. All three must return the same type, std::string; the
// first and last spell it out with std::string{...}, because a bare
// string literal would be a different type (const char*).
std::string describe(const Cleanup& rule) {
    return std::visit(overloaded{
                          [](const TrimTrailing&) { return std::string{"trim"}; },
                          [](const ExpandTabs& tabs) { return "tabs:" + std::to_string(tabs.width); },
                          [](const CollapseBlankLines&) { return std::string{"collapse-blank"}; },
                      },
                      rule);
}

// Runs the rule on the document. [&] lets each lambda use `document` by
// reference, so the edits change the caller's document, not a copy.
// The line rules go through edit_lines (the function template in
// edit_lines.hpp): trim passes the function trim_trailing itself, and tabs
// passes a lambda. Collapsing works on the whole list, so it is called
// directly.
void apply(const Cleanup& rule, Document& document) {
    std::visit(overloaded{
                   [&](const TrimTrailing&) { edit_lines(document, trim_trailing); },
                   [&](const ExpandTabs& tabs) {
                       // parse_cleanup never makes a width below 1, but a
                       // caller can write ExpandTabs{0} directly.
                       // Checked first, so an empty document is refused too.
                       if (tabs.width < 1) {
                           throw std::invalid_argument{"apply: tab width must be at least 1"};
                       }
                       // [width = tabs.width] copies the width into the
                       // lambda under a new name; edit_lines calls it once
                       // per line.
                       edit_lines(document, [width = tabs.width](std::string& line) { expand_tabs(line, width); });
                   },
                   [&](const CollapseBlankLines&) { collapse_blank_lines(document.lines); },
               },
               rule);
}
// [/snippet:cleanup-impl]
