#include "families.hpp"

#include <string>

std::string TextButton::render() const {
    return "[ " + label() + " ]";
}

std::string TextCheckbox::render() const {
    return std::string{checked() ? "[x] " : "[ ] "} + label();
}

namespace {
std::string escaped(const std::string& text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c;
        }
    }
    return out;
}
}  // namespace

std::string HtmlButton::render() const {
    return "<button>" + escaped(label()) + "</button>";
}

std::string HtmlCheckbox::render() const {
    return std::string{"<label><input type=\"checkbox\""} + (checked() ? " checked" : "") +
           "> " + escaped(label()) + "</label>";
}
