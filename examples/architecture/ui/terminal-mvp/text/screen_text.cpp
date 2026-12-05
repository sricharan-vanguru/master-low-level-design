#include "screen_text.hpp"

#include <algorithm>

namespace text {

namespace {

template <typename Ids>
std::string list(const Ids& ids) {
    std::string out;
    for (const domain::StudentId& id : ids) out += (out.empty() ? "" : " ") + id.text();
    return out.empty() ? "none" : out;
}

}  // namespace

std::vector<std::string> screen(const domain::Course& course) {
    return {
        course.code().text() + " " + course.title() + ", " + std::to_string(course.seated().size()) +
            " of " + std::to_string(course.capacity()) + " seats taken",
        "  seated:  " + list(course.seated()),
        "  waiting: " + list(course.waitlist()),
    };
}

std::string enrolled(const domain::StudentId& student, domain::JoinResult result,
                     const domain::Course& course) {
    switch (result) {
        case domain::JoinResult::seated: return student.text() + " has a seat";
        case domain::JoinResult::waitlisted: {
            const auto& line = course.waitlist();
            const auto place = std::find(line.begin(), line.end(), student) - line.begin() + 1;
            return student.text() + " is waiting, position " + std::to_string(place);
        }
        case domain::JoinResult::already_in_course: break;
    }
    return student.text() + " is already in " + course.code().text();
}

std::string dropped(const domain::StudentId& student, domain::LeaveResult result,
                    const domain::Course& course) {
    switch (result) {
        case domain::LeaveResult::left_seat: return student.text() + " left " + course.code().text();
        case domain::LeaveResult::left_waitlist: return student.text() + " left the waitlist";
        case domain::LeaveResult::not_in_course: break;
    }
    return student.text() + " is not in " + course.code().text();
}

std::string not_a_student_id(std::string_view typed) {
    return "'" + std::string{typed} + "' is not a student id, such as S1";
}

std::string unknown_command(std::string_view typed) {
    return "unknown command '" + std::string{typed} + "'; try enroll S1 or drop S1";
}

Typed split(std::string_view line) {
    const std::size_t space = line.find(' ');
    if (space == std::string_view::npos) return {std::string{line}, ""};
    return {std::string{line.substr(0, space)}, std::string{line.substr(space + 1)}};
}

}  // namespace text
