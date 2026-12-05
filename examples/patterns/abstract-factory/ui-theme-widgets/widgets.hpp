#pragma once

#include <string>
#include <utility>

// [snippet:products]
// Anything that can be drawn on a screen. This is an interface: it has a
// virtual destructor and one pure virtual function (`= 0`), so no one can
// create a plain Widget, only an object of a class derived from it.
// render() returns the widget as text: a line of console text or of HTML,
// depending on which family the real object belongs to.
class Widget {
public:
    // Virtual, so that deleting a widget through a Widget pointer (which
    // is what std::unique_ptr<Widget> does) runs the real class's
    // destructor too, not only Widget's.
    virtual ~Widget() = default;
    Widget(const Widget&) = delete;  // owned through unique_ptr, never copied
    Widget& operator=(const Widget&) = delete;
    // `= 0` makes this pure virtual: every concrete widget must say how
    // it looks. `const`: drawing a widget does not change it.
    virtual std::string render() const = 0;

protected:
    // Protected: only a derived class's constructor can call it, so the
    // only way to get a Widget is to make a concrete one.
    Widget() = default;
};

// The product kinds. Each holds what every family needs; a family
// decides only how it looks.
// A Button is a label and nothing else. It does not override render(),
// so it is still abstract: a real button is a TextButton or HtmlButton.
class Button : public Widget {
public:
    const std::string& label() const { return label_; }

protected:
    // The label is taken by value and then moved into label_: a caller
    // passing a temporary string pays for no copy at all. `explicit`
    // stops a plain string from turning into a Button by accident.
    explicit Button(std::string label) : label_{std::move(label)} {}

private:
    std::string label_;
};

// A Checkbox is a label plus an on/off state. The state belongs to the
// kind, not the family, so toggle() works the same for every family.
class Checkbox : public Widget {
public:
    const std::string& label() const { return label_; }
    bool checked() const { return checked_; }
    // Flips the state: on becomes off, off becomes on.
    void toggle() { checked_ = !checked_; }

protected:
    Checkbox(std::string label, bool checked) : label_{std::move(label)}, checked_{checked} {}

private:
    std::string label_;
    bool checked_;
};
// [/snippet:products]
