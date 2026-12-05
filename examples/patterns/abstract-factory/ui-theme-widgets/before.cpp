#include "before.hpp"

#include <string>

#include "families.hpp"

namespace before {

// [snippet:before]
// Builds the settings screen as text, one widget per line. Every screen
// function receives the UI as a Ui value and picks the concrete classes
// itself, in an if/else with one branch per UI.
std::string settings_screen(Ui ui, const Settings& settings) {
    std::string out;
    if (ui == Ui::html) {
        // HtmlCheckbox{...} creates a temporary widget, .render() draws it,
        // and the temporary is destroyed at the end of the statement.
        out += HtmlCheckbox{"Send usage reports", settings.usage_reports}.render() + '\n';
        out += HtmlCheckbox{"Install updates automatically", settings.auto_update}.render() + '\n';
        out += HtmlButton{"Save"}.render() + '\n';
    } else {
        // The same three widgets, written out again with the Text classes.
        out += TextCheckbox{"Send usage reports", settings.usage_reports}.render() + '\n';
        out += TextCheckbox{"Install updates automatically", settings.auto_update}.render() + '\n';
        out += TextButton{"Save"}.render() + '\n';
    }
    return out;
}

// The bug: the checkbox line names TextCheckbox whatever `ui` is, so the
// HTML login screen starts with the text line "[ ] Remember me". Nothing
// stops it: the compiler sees a valid class name either way.
std::string login_screen(Ui ui) {
    std::string out;
    out += TextCheckbox{"Remember me", false}.render() + '\n';  // the same on both, surely?
    // Only the button looks at ui. `?:` picks one of two strings: the HTML
    // button's when ui is html, the text button's otherwise.
    out += (ui == Ui::html ? HtmlButton{"Sign in"}.render() : TextButton{"Sign in"}.render()) + '\n';
    return out;
}
// [/snippet:before]

}  // namespace before
