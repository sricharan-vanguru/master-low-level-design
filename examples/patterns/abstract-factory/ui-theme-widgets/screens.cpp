#include "screens.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// Refuses an empty pointer, so render() can call every widget safely.
// std::move hands the pointer on to the vector, which now owns the widget.
void Screen::add(std::unique_ptr<Widget> widget) {
    if (!widget) {
        throw std::invalid_argument{"a screen cannot hold a null widget"};
    }
    widgets_.push_back(std::move(widget));
}

// widget->render() is a virtual call: it runs the render of the widget's
// real class (TextButton, HtmlCheckbox, ...), whatever family it is.
std::string Screen::render() const {
    std::string out;
    for (const auto& widget : widgets_) {
        out += widget->render() + '\n';
    }
    return out;
}

// [snippet:screens-impl]
// Asks the factory for two checkboxes and a button, in the order they
// appear on the screen. Only the kinds are named here (make_checkbox,
// make_button); which family's class is created is decided by the
// factory that was passed in. The checkbox states come from settings.
Screen settings_screen(const WidgetFactory& widgets, const Settings& settings) {
    Screen screen;
    // make_checkbox returns a std::unique_ptr<Checkbox>. It is a temporary,
    // so it is moved straight into add's std::unique_ptr<Widget> parameter
    // (a Checkbox is a Widget): no std::move is needed here.
    screen.add(widgets.make_checkbox("Send usage reports", settings.usage_reports));
    screen.add(widgets.make_checkbox("Install updates automatically", settings.auto_update));
    screen.add(widgets.make_button("Save"));
    // The screen, with the widgets it now owns, goes back to the caller:
    // moved out, or built in the caller's place by the compiler directly.
    return screen;
}

// The same shape as settings_screen: no `if` on the UI, so this screen
// cannot mix families the way the before-version's login screen did.
Screen login_screen(const WidgetFactory& widgets) {
    Screen screen;
    screen.add(widgets.make_checkbox("Remember me", false));
    screen.add(widgets.make_button("Sign in"));
    return screen;
}
// [/snippet:screens-impl]
