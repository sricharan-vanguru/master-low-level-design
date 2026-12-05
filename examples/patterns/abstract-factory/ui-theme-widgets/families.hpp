#pragma once

#include <string>
#include <utility>

#include "widgets.hpp"

// [snippet:text-family]
// The text-mode family, for the console over SSH.
// TextButton draws as "[ label ]", for example "[ Save ]". `final` means
// no class may derive from it: it is a finished, concrete widget.
class TextButton final : public Button {
public:
    // Hands the label on to Button's constructor, which stores it. Being
    // derived from Button is what lets it call that protected constructor.
    explicit TextButton(std::string label) : Button{std::move(label)} {}
    // `override` asks the compiler to check that this really replaces
    // Widget::render; a typo in the signature becomes an error.
    std::string render() const override;
};

// TextCheckbox draws as "[x] label" when checked, "[ ] label" when not.
class TextCheckbox final : public Checkbox {
public:
    TextCheckbox(std::string label, bool checked) : Checkbox{std::move(label), checked} {}
    std::string render() const override;
};
// [/snippet:text-family]

// [snippet:html-family]
// The web family, for the browser.
// HtmlButton draws as "<button>label</button>", with the label escaped:
// characters such as & and < are written as &amp; and &lt; so that they
// show as text instead of being read as HTML.
class HtmlButton final : public Button {
public:
    explicit HtmlButton(std::string label) : Button{std::move(label)} {}
    std::string render() const override;
};

// HtmlCheckbox draws as a checkbox input inside a label element, with
// the word "checked" added when it is on, and the label escaped too.
class HtmlCheckbox final : public Checkbox {
public:
    HtmlCheckbox(std::string label, bool checked) : Checkbox{std::move(label), checked} {}
    std::string render() const override;
};
// [/snippet:html-family]
