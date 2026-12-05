#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "widgets.hpp"

// [snippet:factory]
// The abstract factory: one function per product kind. A screen that
// gets all its widgets from one factory gets them all from one family.
// Each make_ function creates a new widget and hands it to the caller as
// a std::unique_ptr: the caller becomes its only owner, and it is deleted
// automatically when that owner lets it go. The factory keeps nothing.
class WidgetFactory {
public:
    virtual ~WidgetFactory() = default;
    // Pure virtual (`= 0`): each family's factory decides which concrete
    // class to create. The return type is the kind (Button, Checkbox), so
    // the caller can use a Checkbox's toggle() without knowing the family.
    // `const`: making a widget does not change the factory.
    virtual std::unique_ptr<Button> make_button(std::string label) const = 0;
    virtual std::unique_ptr<Checkbox> make_checkbox(std::string label, bool checked) const = 0;

protected:
    // Protected, so only derived classes use them. A TextWidgets can still
    // be copied as a whole, but code holding two WidgetFactory references
    // cannot assign one to the other and copy only the base part (slicing).
    WidgetFactory() = default;
    WidgetFactory(const WidgetFactory&) = default;
    WidgetFactory& operator=(const WidgetFactory&) = default;
};

// One concrete factory per family.
// TextWidgets makes only text-mode widgets: TextButton and TextCheckbox.
class TextWidgets final : public WidgetFactory {
public:
    std::unique_ptr<Button> make_button(std::string label) const override;
    std::unique_ptr<Checkbox> make_checkbox(std::string label, bool checked) const override;
};

// HtmlWidgets makes only web widgets: HtmlButton and HtmlCheckbox.
class HtmlWidgets final : public WidgetFactory {
public:
    std::unique_ptr<Button> make_button(std::string label) const override;
    std::unique_ptr<Checkbox> make_checkbox(std::string label, bool checked) const override;
};
// [/snippet:factory]

// [snippet:choose]
// Choose the family once, at startup. Throws std::invalid_argument for
// an unknown name.
// ui is "text" or "html". The result is a new factory owned by the
// caller, returned as the abstract WidgetFactory, so the caller does not
// learn which concrete factory it got. std::string_view is a read-only
// view of the caller's characters, so a string literal is not copied.
std::unique_ptr<WidgetFactory> widgets_for(std::string_view ui);
// [/snippet:choose]
