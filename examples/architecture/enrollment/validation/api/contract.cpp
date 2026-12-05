#include "contract.hpp"

#include <cstdio>
#include <string_view>

namespace api {

namespace {

// Field names can come from the client, so every string is escaped.
std::string quoted(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            char escaped[7];
            std::snprintf(escaped, sizeof escaped, "\\u%04x", static_cast<unsigned>(c));
            out += escaped;
        } else {
            out += c;
        }
    }
    return out + '"';
}

std::string_view name(Outcome outcome) {
    switch (outcome) {
        case Outcome::created: return "created";
        case Outcome::ok: return "ok";
        case Outcome::invalid_request: return "invalid_request";
        case Outcome::not_found: return "not_found";
        case Outcome::refused: return "refused";
        case Outcome::internal_error: break;
    }
    return "internal_error";
}

}  // namespace

Reply created() { return Reply{Outcome::created, {}, {}}; }
Reply ok(std::string detail) { return Reply{Outcome::ok, std::move(detail), {}}; }
Reply invalid_request(std::vector<FieldProblem> problems) {
    return Reply{Outcome::invalid_request, {}, std::move(problems)};
}
Reply not_found(std::string what) { return Reply{Outcome::not_found, std::move(what), {}}; }
Reply refused(std::string why) { return Reply{Outcome::refused, std::move(why), {}}; }
Reply internal_error() { return Reply{Outcome::internal_error, {}, {}}; }

int status_code(Outcome outcome) {
    switch (outcome) {
        case Outcome::created: return 201;
        case Outcome::ok: return 200;
        case Outcome::invalid_request: return 400;
        case Outcome::not_found: return 404;
        case Outcome::refused: return 409;
        case Outcome::internal_error: break;
    }
    return 500;
}

std::string to_json(const Reply& reply) {
    if (reply.outcome == Outcome::created) return "{\"result\":\"created\"}";
    if (reply.outcome == Outcome::ok) return "{\"result\":" + quoted(reply.detail) + '}';
    std::string out = "{\"error\":" + quoted(name(reply.outcome));
    if (!reply.detail.empty()) out += ",\"detail\":" + quoted(reply.detail);
    if (!reply.problems.empty()) {
        out += ",\"problems\":[";
        for (std::size_t i = 0; i < reply.problems.size(); ++i) {
            if (i != 0) out += ',';
            out += "{\"field\":" + quoted(reply.problems[i].field) +
                   ",\"problem\":" + quoted(reply.problems[i].problem) + '}';
        }
        out += ']';
    }
    return out + '}';
}

}  // namespace api
