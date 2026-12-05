#include "console_presenter.hpp"

#include <sstream>
#include <vector>

namespace console {

namespace {

std::string names(const std::vector<use_cases::StudentLine>& lines) {
    if (lines.empty()) return "(none)";
    std::string text;
    for (const use_cases::StudentLine& line : lines) {
        if (!text.empty()) text += ", ";
        text += line.id + ' ' + line.name;
    }
    return text;
}

}  // namespace

std::string present(const use_cases::AddCourseResponse& response) {
    using use_cases::AddCourseStatus;
    switch (response.status) {
    case AddCourseStatus::added: return "ok: course " + response.code + " added";
    case AddCourseStatus::already_exists:
        return "refused: course " + response.code + " already exists";
    case AddCourseStatus::invalid_capacity: return refuse_bad_capacity();
    }
    return refuse_bad_capacity();  // not reached
}

std::string present(const use_cases::AddStudentResponse& response) {
    if (response.status == use_cases::AddStudentStatus::added) {
        return "ok: student " + response.id + " added";
    }
    return "refused: student " + response.id + " already exists";
}

// [snippet:present-enroll]
// Words one enroll response as the console's reply: "ok: ..." for the two
// statuses that changed the course, "refused: ..." for the four that did
// not. It makes no decisions; the status already says what happened, and
// the response carries the ids to name.
std::string present(const use_cases::EnrollResponse& response) {
    // Short names for the two ids. They are references, so nothing is copied.
    const std::string& student = response.student;
    const std::string& code = response.course;
    // Lets the cases below say EnrollStatus::seated instead of
    // use_cases::EnrollStatus::seated.
    using use_cases::EnrollStatus;
    // One case per status, each returning its text at once.
    switch (response.status) {
    case EnrollStatus::seated: return "ok: " + student + " enrolled in " + code;
    case EnrollStatus::waitlisted:
        // Only here is position used: 1 means first in line.
        return "ok: " + student + " waitlisted for " + code + " (position " +
               std::to_string(response.position) + ")";
    case EnrollStatus::already_seated:
        return "refused: " + student + " is already enrolled in " + code;
    case EnrollStatus::already_waitlisted:
        return "refused: " + student + " is already on the waitlist for " + code;
    case EnrollStatus::no_such_student: return "refused: no student " + student;
    case EnrollStatus::no_such_course: return "refused: no course " + code;
    }
    // Every status returns above; this line only satisfies the compiler.
    return "refused: no course " + code;  // not reached
}
// [/snippet:present-enroll]

std::string present(const use_cases::DropResponse& response) {
    const std::string& student = response.student;
    const std::string& code = response.course;
    using use_cases::DropStatus;
    switch (response.status) {
    case DropStatus::left_seat:
        if (response.promoted) {
            return "ok: " + student + " dropped " + code + "; " + *response.promoted +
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

std::string present(const use_cases::ReportResponse& response) {
    if (!response.report) return "refused: no course " + response.course;
    const use_cases::CourseReport& report = *response.report;
    std::ostringstream out;
    out << "ok: " << response.course << ' ' << report.title << ", " << report.seated.size() << '/'
        << report.capacity << " seats taken\n"
        << "  seated: " << names(report.seated) << '\n'
        << "  waitlist: " << names(report.waitlist);
    return out.str();
}

std::string refuse_empty() { return "refused: empty command"; }

std::string refuse_unknown(std::string_view command) {
    return "refused: unknown command " + std::string{command};
}

std::string refuse_usage(std::string_view usage) { return "refused: usage: " + std::string{usage}; }

std::string refuse_bad_capacity() {
    return "refused: capacity must be a whole number of at least 1";
}

}  // namespace console
