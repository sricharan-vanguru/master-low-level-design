#pragma once

#include <string>
#include <string_view>
#include <variant>

#include "document.hpp"

// [snippet:cleanup]
// The cleanup rules a settings file can name. The set is closed: adding a
// rule means editing this file, and the compiler then reports every
// std::visit that does not handle it. Each rule is a plain value: it can
// be copied, compared, and turned back into its setting.
// A rule with no settings is an empty struct: its type alone says which
// rule it is. Two TrimTrailing values are always equal.
struct TrimTrailing {
    bool operator==(const TrimTrailing&) const = default;
};

struct ExpandTabs {
    int width = 4;  // parse_cleanup gives 1 to 8
    bool operator==(const ExpandTabs&) const = default;
};

struct CollapseBlankLines {
    bool operator==(const CollapseBlankLines&) const = default;
};

// A Cleanup holds exactly one of the three rules. Two Cleanups are equal
// when they hold the same kind of rule with equal members: a Cleanup
// holding ExpandTabs{2} equals another holding ExpandTabs{2}, but not one
// holding ExpandTabs{4} or TrimTrailing{}.
using Cleanup = std::variant<TrimTrailing, ExpandTabs, CollapseBlankLines>;

// Accepts "trim", "tabs:1" to "tabs:8", and "collapse-blank".
// Throws std::invalid_argument for anything else.
Cleanup parse_cleanup(std::string_view setting);

// The setting that parse_cleanup turns into this rule.
std::string describe(const Cleanup& rule);

// Changes `document` as the rule says: trims every line, expands tabs in
// every line, or collapses runs of blank lines.
// Throws std::invalid_argument for an ExpandTabs width below 1.
void apply(const Cleanup& rule, Document& document);
// [/snippet:cleanup]
