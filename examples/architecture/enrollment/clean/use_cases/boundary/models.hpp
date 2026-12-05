#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// Request and response models: plain data that crosses the boundary of
// the use-cases ring. They name no entity, so code outside the ring can
// use them without seeing the entities.
namespace use_cases {

// [snippet:enroll-models]
// What the enroll use case needs to start: which student, which course.
// Both are plain std::string ids ("S1", "CS101"), not entity types, so a
// controller can build one without including any entity header.
struct EnrollRequest {
    std::string student;
    std::string course;
};

// Every way an enroll request can end. The first two mean the course
// changed; the other four are refusals and change nothing. `enum class`
// keeps the names inside the type, so code writes EnrollStatus::seated.
enum class EnrollStatus {
    seated,
    waitlisted,
    already_seated,
    already_waitlisted,
    no_such_student,
    no_such_course,
};

// Carries everything a presenter needs, including what was asked, so a
// presenter never needs the request.
// The `= ...` after each member is its default, used when a response is
// made without that value. position is only meaningful for waitlisted;
// it stays 0 for every other status.
struct EnrollResponse {
    EnrollStatus status = EnrollStatus::no_such_course;
    std::string student;
    std::string course;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};
// [/snippet:enroll-models]

struct AddCourseRequest {
    std::string code;
    int capacity = 0;
    std::string title;
};
enum class AddCourseStatus { added, already_exists, invalid_capacity };
struct AddCourseResponse {
    AddCourseStatus status = AddCourseStatus::invalid_capacity;
    std::string code;
};

struct AddStudentRequest {
    std::string id;
    std::string name;
};
enum class AddStudentStatus { added, already_exists };
struct AddStudentResponse {
    AddStudentStatus status = AddStudentStatus::already_exists;
    std::string id;
};

struct DropRequest {
    std::string student;
    std::string course;
};
enum class DropStatus { left_seat, left_waitlist, not_in_course, no_such_course };
struct DropResponse {
    DropStatus status = DropStatus::no_such_course;
    std::string student;
    std::string course;
    std::optional<std::string> promoted;  // who took the freed seat, if anyone
};

struct ReportRequest {
    std::string course;
};
struct StudentLine {
    std::string id;
    std::string name;
};
struct CourseReport {
    std::string title;
    int capacity = 0;
    std::vector<StudentLine> seated;
    std::vector<StudentLine> waitlist;
};
struct ReportResponse {
    std::string course;
    std::optional<CourseReport> report;  // nothing if there is no such course
};

}  // namespace use_cases
