#pragma once

#include <memory>
#include <string>
#include <vector>

#include "settings.hpp"
#include "widget_factory.hpp"
#include "widgets.hpp"

// [snippet:screens]
// A screen owns its widgets and keeps no link to the factory that made them.
class Screen final {
public:
    // Takes ownership of one widget: the std::unique_ptr is taken by value,
    // so the caller must hand theirs over (a temporary, or std::move).
    void add(std::unique_ptr<Widget> widget);  // throws std::invalid_argument for null
    // Renders the widgets in the order they were added, each followed by
    // a newline. An empty screen renders as an empty string.
    std::string render() const;                // one widget per line
    // A unique_ptr cannot be copied, so code that tries to copy a Screen
    // does not compile; a Screen can be moved, which is how the screen
    // functions below can return one by value.

private:
    // Each element owns one widget. The vector stores Widget pointers, so
    // it can hold buttons and checkboxes of any family side by side. When
    // the screen is destroyed, the vector deletes every widget.
    std::vector<std::unique_ptr<Widget>> widgets_;
};

// The client code: it knows product kinds, never families.
// Each builds one screen from whatever factory it is given, borrowed for
// the call only (`const WidgetFactory&`), and returns the screen by value.
Screen settings_screen(const WidgetFactory& widgets, const Settings& settings);
Screen login_screen(const WidgetFactory& widgets);
// [/snippet:screens]
