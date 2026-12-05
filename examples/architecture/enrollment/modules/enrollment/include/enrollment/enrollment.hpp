#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "enrollment/events.hpp"

// Only declared: the enrollment module asks the students module
// questions, but its users do not need the students module to use it.
namespace students {
class Directory;
}  // namespace students

namespace enrollment {

// [snippet:results]
enum class AddCourseResult { added, already_exists, invalid_capacity };

enum class EnrollStatus {
    seated,
    waitlisted,
    already_seated,
    already_waitlisted,
    no_such_student,
    no_such_course,
};
struct EnrollResult {
    EnrollStatus status = EnrollStatus::no_such_course;
    std::size_t position = 0;  // place on the waitlist, from 1, when waitlisted
};

enum class DropStatus { left_seat, left_waitlist, not_in_course, no_such_course };
struct DropResult {
    DropStatus status = DropStatus::no_such_course;
    std::optional<std::string> promoted;  // who took the freed seat, if anyone
};

struct StudentLine {
    std::string id;
    std::string name;
};

struct CourseReport {
    std::string code;
    std::string title;
    int capacity = 0;
    std::vector<StudentLine> seated;
    std::vector<StudentLine> waitlist;
};
// [/snippet:results]

// [snippet:enrollment]
// The enrollment module's public interface: courses, seats, and
// waitlists. The course type that keeps the rules is private to the
// module, so this class holds its state behind a pointer (PImpl).
// Callers pass plain values (ids, codes, a capacity) and get back the plain
// result types declared above, so no caller ever sees a Course. Refusals
// are statuses in those results, not exceptions.
class Enrollment {
public:
    // `students` must outlive this object.
    // It only borrows the directory, to ask questions about students; the
    // students module still owns that data. The constructor also creates
    // the hidden State on the heap.
    explicit Enrollment(const students::Directory& students);
    // Only declared here. State is incomplete in this header, and the
    // unique_ptr's destructor must see the complete type to delete it, so
    // the body (= default) is written in enrollment.cpp.
    ~Enrollment();  // defined where State is complete
    // `= delete` forbids copying: a copy would have to duplicate the
    // courses and the listeners, and unique_ptr cannot be copied anyway.
    // With these declared, no move operations are generated either.
    Enrollment(const Enrollment&) = delete;
    Enrollment& operator=(const Enrollment&) = delete;

    // Each of these works on courses kept inside State. enroll and drop
    // also publish an event (see events.hpp) when a student gains a seat
    // or a waitlist place.
    AddCourseResult add_course(const std::string& code, int capacity, const std::string& title);
    EnrollResult enroll(const std::string& student, const std::string& course);
    DropResult drop(const std::string& student, const std::string& course);
    // Empty for an unknown course code. Names come from the students module.
    std::optional<CourseReport> report(const std::string& course) const;

    // Listeners are called in the order they subscribed. Throws
    // std::invalid_argument for an empty listener.
    void subscribe(Listener listener);

private:
    // A forward declaration: "a struct called State exists". Code can hold
    // a pointer to it without knowing what is inside, which is what keeps
    // course.hpp out of this header.
    struct State;  // defined in enrollment.cpp

    // Calls every subscribed listener with the event, in subscription order.
    void publish(const Event& event) const;

    const students::Directory* students_;  // non-owning, never null
    std::unique_ptr<State> state_;          // owned, never null
};
// [/snippet:enrollment]

}  // namespace enrollment
