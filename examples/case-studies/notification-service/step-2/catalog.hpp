#pragma once

#include <map>
#include <string>
#include <string_view>

#include "message.hpp"

namespace notify {

// [snippet:template]
// Text with {field} placeholders: "Your order {order} has shipped."
// A field name is letters, digits, and '_'. There is no way to write a
// literal brace; no message needs one yet.
class Template {
public:
    // Throws std::invalid_argument for a brace that does not open a
    // well-formed placeholder: "{name" (never closed), "name}" (a '}' on
    // its own), "{}" (no name), "{first name}" (a space in the name).
    // The text is taken by value and moved in, so a caller passing a
    // temporary string pays for no copy.
    explicit Template(std::string text);

    // Every placeholder replaced by its field's value. A value is
    // inserted as it is and never expanded again, so a value that
    // contains "{code}" stays "{code}". Throws std::invalid_argument
    // naming the first field that has no value; then nothing is sent.
    // Fields the template does not use are ignored.
    [[nodiscard]] std::string render(const std::map<std::string, std::string>& fields) const;

    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    std::string text_;
};
// [/snippet:template]

// [snippet:catalog]
// One kind of notification: the channels it goes out on, and the text
// for each. A required kind (a password reset code) is sent even on a
// channel the user turned off, because it is not optional for them.
struct Kind {
    // The subject and body for one channel, each a checked Template.
    struct Text {
        Template subject;  // empty for SMS
        Template body;
    };
    std::string name;
    bool required = false;
    // One entry per channel the kind goes out on, kept in Channel order.
    std::map<Channel, Text> channels;
};

// All kinds, by name. Filled once at start-up, then only read.
class Catalog {
public:
    // Throws std::invalid_argument for an empty name, a name already
    // added, a kind with no channels, or an SMS with a subject.
    void add(Kind kind);

    // nullptr for an unknown name. The pointer is valid while the
    // catalog lives (adding other kinds does not move this one).
    [[nodiscard]] const Kind* find(std::string_view name) const;

private:
    // std::less<> (a "transparent" comparison) lets find look up a
    // std::string_view key directly, without building a std::string.
    std::map<std::string, Kind, std::less<>> kinds_;
};
// [/snippet:catalog]

}  // namespace notify
