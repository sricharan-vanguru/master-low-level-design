#include "adapters.hpp"

#include <cstdio>

namespace meters {

std::string audit_value(std::string_view raw) {
    if (raw.empty()) return "-";
    std::string out;
    bool quoted = false;
    for (const char c : raw) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte > 0x20 && byte < 0x7f && c != '"' && c != '\\') {
            out += c;
        } else {
            char hex[5];
            std::snprintf(hex, sizeof hex, "\\x%02x", static_cast<unsigned>(byte));
            out += hex;
            quoted = true;
        }
    }
    return quoted ? '"' + out + '"' : out;
}

void StreamAudit::record(std::string_view event, std::string_view detail) noexcept {
    try {
        out_ << "audit event=" << event << " detail=" << audit_value(detail) << '\n';
    } catch (...) {
        // Lost. A real audit log would count the loss, or stop accepting
        // packets if every event must be kept.
    }
}

}  // namespace meters
