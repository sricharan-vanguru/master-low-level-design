#include "dto.hpp"

namespace api {

namespace {

std::string quoted(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + '"';
}

}  // namespace

std::optional<EnrollRequest> parse_enroll_request(std::string_view query) {
    std::optional<std::string> student;
    std::optional<std::string> course;
    while (!query.empty()) {
        const std::size_t end = query.find('&');
        const std::string_view pair = query.substr(0, end);
        query.remove_prefix(end == std::string_view::npos ? query.size() : end + 1);
        const std::size_t equals = pair.find('=');
        if (equals == std::string_view::npos) continue;
        const std::string_view key = pair.substr(0, equals);
        const std::string value{pair.substr(equals + 1)};
        if (key == "student") student = value;
        if (key == "course") course = value;
    }
    if (!student || !course) return std::nullopt;
    return EnrollRequest{*student, *course};
}

std::string to_json(const EnrollReply& reply) {
    std::string out = "{\"status\":" + quoted(reply.status);
    if (reply.position != 0) out += ",\"position\":" + std::to_string(reply.position);
    return out + '}';
}

std::string to_json(const CourseView& view) {
    return "{\"code\":" + quoted(view.code) + ",\"title\":" + quoted(view.title) +
           ",\"capacity\":" + std::to_string(view.capacity) +
           ",\"seats_taken\":" + std::to_string(view.seats_taken) +
           ",\"waiting\":" + std::to_string(view.waiting) + '}';
}

}  // namespace api
