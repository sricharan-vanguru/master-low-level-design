#include "console.hpp"

#include <charconv>
#include <optional>
#include <sstream>
#include <system_error>
#include <vector>

namespace presentation {

namespace {

using Words = std::vector<std::string>;
using application::EnrollmentService;

Words split(std::string_view line) {
    Words words;
    std::istringstream in{std::string{line}};
    for (std::string word; in >> word;) words.push_back(word);
    return words;
}

// The words from `first` on, joined by single spaces.
std::string join_from(const Words& words, std::size_t first) {
    std::string text;
    for (std::size_t i = first; i < words.size(); ++i) {
        if (i > first) text += ' ';
        text += words[i];
    }
    return text;
}

std::optional<int> whole_number(const std::string& text) {
    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return value;
}

std::string add_course(EnrollmentService& service, const Words& words) {
    if (words.size() < 4) return "refused: usage: course <code> <capacity> <title>";
    const std::string& code = words[1];
    const std::optional<int> capacity = whole_number(words[2]);
    const std::string invalid = "refused: capacity must be a whole number of at least 1";
    if (!capacity) return invalid;
    switch (service.add_course(code, *capacity, join_from(words, 3))) {
    case application::AddCourseResult::added: return "ok: course " + code + " added";
    case application::AddCourseResult::already_exists:
        return "refused: course " + code + " already exists";
    case application::AddCourseResult::invalid_capacity: return invalid;
    }
    return invalid;  // not reached
}

std::string add_student(EnrollmentService& service, const Words& words) {
    if (words.size() < 3) return "refused: usage: student <id> <name>";
    const std::string& id = words[1];
    if (service.add_student(id, join_from(words, 2)) == application::AddStudentResult::added) {
        return "ok: student " + id + " added";
    }
    return "refused: student " + id + " already exists";
}

// [snippet:enroll-reply]
// The presentation half of "enroll": a free function in this file, called
// by Console::run when the first word is "enroll". It only parses the
// words, makes one call into the application layer, and turns the
// EnrollResult into the reply text. Compare it with version 0's enroll:
// the same replies, but no lookups and no rules here. `Words` is this
// file's short name for std::vector<std::string>.
std::string enroll(EnrollmentService& service, const Words& words) {
    if (words.size() != 3) return "refused: usage: enroll <student> <course>";
    const std::string& student = words[1];
    const std::string& code = words[2];
    // The one call that crosses into the application layer.
    const application::EnrollResult result = service.enroll(student, code);
    // Lets the cases below say EnrollStatus::seated instead of
    // application::EnrollStatus::seated, inside this function only.
    using application::EnrollStatus;
    // One reply per status. Every case returns, so none falls through.
    switch (result.status) {
    case EnrollStatus::seated: return "ok: " + student + " enrolled in " + code;
    case EnrollStatus::waitlisted:
        return "ok: " + student + " waitlisted for " + code + " (position " +
               std::to_string(result.position) + ")";
    case EnrollStatus::already_seated:
        return "refused: " + student + " is already enrolled in " + code;
    case EnrollStatus::already_waitlisted:
        return "refused: " + student + " is already on the waitlist for " + code;
    case EnrollStatus::no_such_student: return "refused: no student " + student;
    case EnrollStatus::no_such_course: return "refused: no course " + code;
    }
    return "refused: no course " + code;  // not reached
}
// [/snippet:enroll-reply]

std::string drop(EnrollmentService& service, const Words& words) {
    if (words.size() != 3) return "refused: usage: drop <student> <course>";
    const std::string& student = words[1];
    const std::string& code = words[2];
    const application::DropResult result = service.drop(student, code);
    using application::DropStatus;
    switch (result.status) {
    case DropStatus::left_seat:
        if (result.promoted) {
            return "ok: " + student + " dropped " + code + "; " + *result.promoted +
                   " moved from the waitlist";
        }
        return "ok: " + student + " dropped " + code;
    case DropStatus::left_waitlist: return "ok: " + student + " left the waitlist for " + code;
    case DropStatus::not_in_course:
        return "refused: " + student + " is not enrolled in or waiting for " + code;
    case DropStatus::no_such_course: return "refused: no course " + code;
    }
    return "refused: no course " + code;  // not reached
}

std::string names(const std::vector<application::StudentLine>& lines) {
    if (lines.empty()) return "(none)";
    std::string text;
    for (const application::StudentLine& line : lines) {
        if (!text.empty()) text += ", ";
        text += line.id + ' ' + line.name;
    }
    return text;
}

std::string report(const EnrollmentService& service, const Words& words) {
    if (words.size() != 2) return "refused: usage: report <course>";
    const std::optional<application::CourseReport> found = service.report(words[1]);
    if (!found) return "refused: no course " + words[1];
    std::ostringstream out;
    out << "ok: " << found->code << ' ' << found->title << ", " << found->seated.size() << '/'
        << found->capacity << " seats taken\n"
        << "  seated: " << names(found->seated) << '\n'
        << "  waitlist: " << names(found->waitlist);
    return out.str();
}

}  // namespace

// [snippet:run]
std::string Console::run(std::string_view line) {
    const Words words = split(line);
    if (words.empty()) return "refused: empty command";
    const std::string& command = words[0];
    if (command == "course") return add_course(*service_, words);
    if (command == "student") return add_student(*service_, words);
    if (command == "enroll") return enroll(*service_, words);
    if (command == "drop") return drop(*service_, words);
    if (command == "report") return report(*service_, words);
    return "refused: unknown command " + command;
}
// [/snippet:run]

}  // namespace presentation
