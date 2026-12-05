#include "policies.hpp"

#include <cstdio>

namespace logging {

void PlainFormat::format(Level level, std::string_view message, std::string& out) const {
    out += '[';
    out += name(level);
    out += "] ";
    out += message;
}

namespace {

// Appends text as the inside of a JSON string.
void append_escaped(std::string_view text, std::string& out) {
    for (const char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char code[7];  // \u00XX and the terminating null
                    std::snprintf(code, sizeof code, "\\u%04x", static_cast<unsigned>(c));
                    out += code;
                } else {
                    out += c;
                }
        }
    }
}

}  // namespace

void JsonFormat::format(Level level, std::string_view message, std::string& out) const {
    out += R"({"level":")";
    out += name(level);
    out += R"(","message":")";
    append_escaped(message, out);
    out += R"("})";
}

}  // namespace logging
