#include "enrollment/enrollment.hpp"

#include <map>
#include <stdexcept>
#include <utility>

#include "course.hpp"  // private to this module, found through src/
#include "students/directory.hpp"

namespace enrollment {

// [snippet:state]
// Everything the module keeps. Only this file sees it.
// This is the definition promised by `struct State;` in the header. It
// can name Course because this file includes the private course.hpp. The
// Enrollment object owns exactly one State through its unique_ptr, and the
// State owns the courses and the listeners by value.
struct Enrollment::State {
    std::map<CourseCode, Course> courses;  // looked up by code, such as "CS101"
    std::vector<Listener> listeners;       // called in the order they subscribed
};
// [/snippet:state]

namespace {

template <typename Ids>
std::vector<StudentLine> lines_for(const Ids& ids, const students::Directory& students) {
    std::vector<StudentLine> lines;
    for (const StudentId& id : ids) {
        // Every id in a course was registered, and students are never removed.
        lines.push_back({id, students.name_of(id).value_or("(unknown)")});
    }
    return lines;
}

}  // namespace

Enrollment::Enrollment(const students::Directory& students)
    : students_{&students}, state_{std::make_unique<State>()} {}

Enrollment::~Enrollment() = default;

AddCourseResult Enrollment::add_course(const std::string& code, int capacity,
                                       const std::string& title) {
    if (!Course::is_valid_capacity(capacity)) return AddCourseResult::invalid_capacity;
    return state_->courses.try_emplace(code, code, title, capacity).second
               ? AddCourseResult::added
               : AddCourseResult::already_exists;
}

// [snippet:enroll]
// Enrolls one student in one course, using both other channels between
// modules: it asks the students module a question (a call), and it
// announces a change to whoever listens (an event). Refusals come back as
// a status and change nothing. The course is changed in place in the
// map; the event is published after the change and before the return.
EnrollResult Enrollment::enroll(const std::string& student, const std::string& course) {
    // A call into the students module, through its public interface only.
    // `{EnrollStatus::no_such_student, 0}` builds the EnrollResult to return.
    if (!students_->contains(student)) return {EnrollStatus::no_such_student, 0};  // ask, by id
    // map::find gives an iterator to the matching entry, or end() if there
    // is none. state_-> reaches the hidden State.
    const auto found = state_->courses.find(course);
    if (found == state_->courses.end()) return {EnrollStatus::no_such_course, 0};
    // found->second is the Course stored in the map (found->first is its
    // code). A reference, not a copy: changing target changes the stored
    // course. A std::map never moves its entries, so the reference stays
    // valid until that entry is erased, and nothing here erases one.
    Course& target = found->second;

    // The private Course applies the seat and waitlist rules.
    const EnrollOutcome outcome = target.enroll(student);
    // Only seated and waitlisted changed the course, so only they publish.
    switch (outcome.kind) {
    case EnrollOutcome::Kind::seated:
        // The event carries the code and title, so a listener never has to
        // ask this module for them. publish runs every listener now, before
        // this function returns.
        publish(Seated{student, target.code(), target.title()});  // announce, do not send
        return {EnrollStatus::seated, 0};
    case EnrollOutcome::Kind::waitlisted:
        publish(Waitlisted{student, target.code(), target.title(), outcome.position});
        return {EnrollStatus::waitlisted, outcome.position};
    case EnrollOutcome::Kind::already_seated: return {EnrollStatus::already_seated, 0};
    case EnrollOutcome::Kind::already_waitlisted: return {EnrollStatus::already_waitlisted, 0};
    }
    // Every kind returns above; this line only satisfies the compiler.
    return {EnrollStatus::no_such_course, 0};  // not reached: every kind is handled above
}
// [/snippet:enroll]

DropResult Enrollment::drop(const std::string& student, const std::string& course) {
    const auto found = state_->courses.find(course);
    if (found == state_->courses.end()) return {DropStatus::no_such_course, std::nullopt};
    Course& target = found->second;

    DropOutcome outcome = target.drop(student);
    switch (outcome.kind) {
    case DropOutcome::Kind::left_seat:
        if (outcome.promoted) publish(Promoted{*outcome.promoted, target.code(), target.title()});
        return {DropStatus::left_seat, std::move(outcome.promoted)};
    case DropOutcome::Kind::left_waitlist: return {DropStatus::left_waitlist, std::nullopt};
    case DropOutcome::Kind::not_in_course: return {DropStatus::not_in_course, std::nullopt};
    }
    return {DropStatus::not_in_course, std::nullopt};  // not reached
}

std::optional<CourseReport> Enrollment::report(const std::string& course) const {
    const auto found = state_->courses.find(course);
    if (found == state_->courses.end()) return std::nullopt;
    const Course& target = found->second;
    return CourseReport{target.code(), target.title(), target.capacity(),
                        lines_for(target.seated(), *students_),
                        lines_for(target.waitlist(), *students_)};
}

void Enrollment::subscribe(Listener listener) {
    // Refused here, where the mistake is, rather than in publish later.
    if (!listener) throw std::invalid_argument{"Enrollment::subscribe: empty listener"};
    state_->listeners.push_back(std::move(listener));
}

void Enrollment::publish(const Event& event) const {
    for (const Listener& listener : state_->listeners) listener(event);
}

}  // namespace enrollment
