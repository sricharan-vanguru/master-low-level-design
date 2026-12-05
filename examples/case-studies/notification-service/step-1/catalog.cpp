#include "catalog.hpp"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace notify {

namespace {

bool is_name_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
}

// The end of the placeholder that starts at open (the index of its '}'),
// or npos if the text there is not a well-formed placeholder.
std::size_t placeholder_end(const std::string& text, std::size_t open) {
    std::size_t at = open + 1;
    while (at < text.size() && is_name_char(text[at])) ++at;
    if (at == open + 1 || at == text.size() || text[at] != '}') return std::string::npos;
    return at;
}

}  // namespace

// [snippet:render]
// Checks the whole text once, left to right. placeholder_end (a helper
// above, in the file) looks at the text just after a '{' and returns the
// index of the matching '}' if a name of letters, digits, and '_'
// follows, or std::string::npos ("no position") if not.
Template::Template(std::string text) : text_(std::move(text)) {
    for (std::size_t at = 0; at < text_.size(); ++at) {
        // A '}' met here is not closing any placeholder: closing braces
        // are jumped over below, so this one stands alone.
        if (text_[at] == '}') throw std::invalid_argument("a '}' with no '{' in: " + text_);
        if (text_[at] != '{') continue;  // ordinary text: on to the next character
        const std::size_t end = placeholder_end(text_, at);
        if (end == std::string::npos) throw std::invalid_argument("a bad placeholder in: " + text_);
        at = end;  // jump to the '}'; the loop's ++at then steps past it
    }
}

// Builds the output in one pass: copy the text up to the next '{', put
// the field's value in place of the placeholder, carry on after its '}'.

std::string Template::render(const std::map<std::string, std::string>& fields) const {
    std::string out;
    out.reserve(text_.size());  // room for at least the template's length, to grow less often
    std::size_t at = 0;         // where the next piece of text to copy starts
    while (at < text_.size()) {
        const std::size_t open = text_.find('{', at);  // the next placeholder, searching from at
        if (open == std::string::npos) {
            out.append(text_, at);  // no placeholder left: copy the rest and stop
            break;
        }
        out.append(text_, at, open - at);  // the plain text before the '{': open - at characters
        const std::size_t end = placeholder_end(text_, open);  // well formed: checked when made
        // The name sits between the braces: it starts just after '{' and is
        // end - open - 1 characters long, which leaves out both braces.
        const std::string name = text_.substr(open + 1, end - open - 1);
        const auto found = fields.find(name);  // an iterator: the entry, or fields.end()
        if (found == fields.end()) throw std::invalid_argument("no value for field '" + name + "'");
        out += found->second;  // inserted as it is, never expanded again
        at = end + 1;  // continue in the template just after the '}', not in the value
    }
    return out;
}
// [/snippet:render]

void Catalog::add(Kind kind) {
    if (kind.name.empty()) throw std::invalid_argument("a kind needs a name");
    if (kind.channels.empty()) throw std::invalid_argument("kind '" + kind.name + "' has no channels");
    if (const auto sms = kind.channels.find(Channel::sms);
        sms != kind.channels.end() && !sms->second.subject.text().empty()) {
        throw std::invalid_argument("an SMS has no subject, in kind '" + kind.name + "'");
    }
    std::string name = kind.name;
    if (!kinds_.try_emplace(std::move(name), std::move(kind)).second) {
        throw std::invalid_argument("kind added twice: " + kind.name);  // try_emplace moved nothing
    }
}

const Kind* Catalog::find(std::string_view name) const {
    const auto found = kinds_.find(name);
    return found == kinds_.end() ? nullptr : &found->second;
}

}  // namespace notify
