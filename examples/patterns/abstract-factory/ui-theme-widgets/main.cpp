#include <exception>
#include <iostream>
#include <memory>

#include "screens.hpp"
#include "settings.hpp"
#include "widget_factory.hpp"

// [snippet:usage]
// Draws both screens in each UI, then shows that an unknown UI is refused.
int main() {
    // Designated initializers (C++20): each member is set by name.
    const Settings settings{.usage_reports = false, .auto_update = true};

    // Runs the loop body twice, with ui = "text" and then ui = "html".
    for (const char* ui : {"text", "html"}) {
        // The one place a family is chosen. `widgets` owns the factory, and
        // the factory is destroyed at the end of each pass of the loop.
        const std::unique_ptr<WidgetFactory> widgets = widgets_for(ui);
        std::cout << "== " << ui << " ==\n";
        // *widgets is the factory itself, lent to the screen function as a
        // const WidgetFactory&. The returned Screen is a temporary: it is
        // rendered, then destroyed with its widgets at the end of the
        // statement. The screens do not need the factory to outlive them.
        std::cout << settings_screen(*widgets, settings).render();
        std::cout << login_screen(*widgets).render();
    }

    // "voice" is not a supported UI, so widgets_for throws before it
    // returns anything. std::invalid_argument is a kind of std::exception,
    // so this catch receives it, and what() is the message it was given.
    try {
        widgets_for("voice");
    } catch (const std::exception& error) {
        std::cout << "error: " << error.what() << '\n';
    }
}
// [/snippet:usage]
