#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core {

// [snippet:results]
// Results are in the use cases' own terms, so a driving adapter never
// needs a domain type. Everything here is built from plain standard
// types (enums, std::size_t, std::string, std::vector), which is why
// this header includes no domain header at all: a student id is just a
// std::string on this side of the port.
//
// Each `enum class` lists every answer a use case can give. The names
// stay inside the type (you write AddCourseResult::added), and an enum
// class never turns into an int by accident.
//
// add_course: added, or refused because the code is taken or the
// capacity is below 1.
enum class AddCourseResult { added, already_exists, invalid_capacity };
// add_student: added, or refused because the id is taken.
enum class AddStudentResult { added, already_exists };

// enroll: the first two are successes (the course changed); the other
// four are refusals, after which nothing changed and nobody was told.
enum class EnrollStatus {
    seated,
    waitlisted,
    already_seated,
    already_waitlisted,
    no_such_student,
    no_such_course,
};
// What enroll hands back: the status, plus a number that only means
// something for `waitlisted`. The `= ...` defaults just give every field
// a value; the service always sets both when it returns one.
struct EnrollResult {
    EnrollStatus status = EnrollStatus::no_such_course;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

// drop: left_seat and left_waitlist are successes. not_in_course is a
// refusal for a student who holds neither a seat nor a waitlist place.
// The service does not look the student up, so an id nobody registered
// gets not_in_course too, not a "no such student" answer.
enum class DropStatus { left_seat, left_waitlist, not_in_course, no_such_course };
struct DropResult {
    DropStatus status = DropStatus::no_such_course;
    // std::optional: either holds a student id or is empty. It is set
    // only when a seat was freed and someone on the waitlist took it.
    std::optional<std::string> promoted;  // who took the freed seat, if anyone
};

// One student in a report: the id and the name to print. A plain pair
// of strings, rather than domain::Student, keeps the domain out of the
// driving adapters.
struct StudentLine {
    std::string id;
    std::string name;
};

// A snapshot of one course for display. It is a copy, filled in by the
// service; changing it changes nothing in the store. `seated` is in
// enrollment order, and `waitlist` is first in line first.
struct CourseReport {
    std::string code;
    std::string title;
    int capacity = 0;
    std::vector<StudentLine> seated;
    std::vector<StudentLine> waitlist;
};
// [/snippet:results]

// [snippet:use-cases]
// The driving port: what the outside world can ask the core to do.
// Driving adapters, such as the console, depend on this and nothing
// else in the core.
//
// It is an interface: a class with only pure virtual functions (the
// `= 0` means "no body here; a derived class must supply one"). The
// core's EnrollmentService is the real implementation, and a test can
// supply a fake one. A caller holds an EnrollmentUseCases& and never
// learns which it is talking to. Every function takes plain values (strings,
// and an int capacity) and returns one of the results above; none of them throws for a refused
// request, because a refusal is an expected answer, not an error.
class EnrollmentUseCases {
public:
    // Virtual, so destroying an implementation through a pointer to this
    // interface runs the implementation's destructor too.
    virtual ~EnrollmentUseCases() = default;

    // Adds a course with `capacity` seats. Refuses a capacity below 1 and
    // a code that is already taken.
    virtual AddCourseResult add_course(const std::string& code, int capacity,
                                       const std::string& title) = 0;
    // Registers a student. Refuses an id that is already taken.
    virtual AddStudentResult add_student(const std::string& id, const std::string& name) = 0;
    // Gives `student` a seat in `course`, or a place at the back of its
    // waitlist when every seat is taken. Both ids are checked first.
    virtual EnrollResult enroll(const std::string& student, const std::string& course) = 0;
    // Takes `student` out of `course`. Leaving a seat hands it to the
    // first student on the waitlist, if there is one.
    virtual DropResult drop(const std::string& student, const std::string& course) = 0;
    // A snapshot of `course`, or an empty optional (std::nullopt) if
    // there is no such course. `const`: asking for a report changes
    // nothing.
    virtual std::optional<CourseReport> report(const std::string& course) const = 0;

protected:
    // Protected, not public: only derived classes can construct or copy
    // the interface part, so code holding an EnrollmentUseCases& cannot
    // copy just the base and slice off the rest. The idiom reference on
    // the "Reading the examples" page covers this form of interface.
    EnrollmentUseCases() = default;
    EnrollmentUseCases(const EnrollmentUseCases&) = default;
    EnrollmentUseCases& operator=(const EnrollmentUseCases&) = default;
};
// [/snippet:use-cases]

}  // namespace core
