#include "widget_factory.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "families.hpp"

// [snippet:factory-impl]
// Each function creates one widget of its own family and nothing else.
// std::make_unique<TextButton>(...) creates a TextButton on the heap and
// returns a std::unique_ptr<TextButton> that owns it. The return type
// says std::unique_ptr<Button>, and a unique_ptr to a derived class
// converts to one to its base class, so ownership passes to the caller
// unchanged: the object is still a TextButton. std::move(label) hands the
// string on instead of copying it (the parameter is not used afterwards).
std::unique_ptr<Button> TextWidgets::make_button(std::string label) const {
    return std::make_unique<TextButton>(std::move(label));
}

std::unique_ptr<Checkbox> TextWidgets::make_checkbox(std::string label, bool checked) const {
    return std::make_unique<TextCheckbox>(std::move(label), checked);
}

// The HTML family: the same two functions, the same shape, but each
// names an Html class. Each factory is paired with its widget classes
// here, once, so a screen never picks a widget class itself.
std::unique_ptr<Button> HtmlWidgets::make_button(std::string label) const {
    return std::make_unique<HtmlButton>(std::move(label));
}

std::unique_ptr<Checkbox> HtmlWidgets::make_checkbox(std::string label, bool checked) const {
    return std::make_unique<HtmlCheckbox>(std::move(label), checked);
}
// [/snippet:factory-impl]

// [snippet:choose-impl]
// Compares the name with each supported UI and creates the matching
// factory. Each `return` leaves at once, so reaching the throw means no
// name matched. Comparing a std::string_view with "text" compares the
// characters, not pointers.
std::unique_ptr<WidgetFactory> widgets_for(std::string_view ui) {
    if (ui == "text") {
        return std::make_unique<TextWidgets>();
    }
    if (ui == "html") {
        return std::make_unique<HtmlWidgets>();
    }
    // std::string{ui} copies the view into a real string so it can be
    // joined with +. The message lists what is supported, for example
    // "unknown ui 'voice'; supported: html, text".
    throw std::invalid_argument{"unknown ui '" + std::string{ui} + "'; supported: html, text"};
}
// [/snippet:choose-impl]
