#include "registry.hpp"

#include <optional>
#include <sstream>
#include <type_traits>
#include <utility>

#include "registrar.hpp"

namespace app {

namespace {

template <typename... Handlers>
struct Overloaded : Handlers... {
    using Handlers::operator()...;
};
template <typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;

template <typename Ids>
std::string join_ids(const Ids& ids) {
    std::string text;
    for (const auto& id : ids) text += (text.empty() ? "" : ", ") + id.text();
    return text.empty() ? "(none)" : text;
}

}  // namespace

// The commit below relies on these moves not throwing.
static_assert(std::is_nothrow_move_assignable_v<domain::Course>);
static_assert(std::is_nothrow_move_assignable_v<domain::StudentLoad>);

std::string Registry::add_course(std::string_view code, int capacity, const std::string& title) {
    const std::optional<domain::CourseCode> parsed = domain::CourseCode::parse(code);
    if (!parsed) return "refused: " + std::string{code} + " is not a course code";
    if (capacity < 1) return "refused: a course needs at least one seat";
    if (courses_.count(*parsed) != 0) return "refused: course " + parsed->text() + " already exists";
    courses_.emplace(*parsed, domain::Course{*parsed, title, capacity});
    return "ok: course " + parsed->text() + " added";
}

std::string Registry::add_student(std::string_view id) {
    const std::optional<domain::StudentId> parsed = domain::StudentId::parse(id);
    if (!parsed) return "refused: " + std::string{id} + " is not a student id";
    if (!loads_.emplace(*parsed, domain::StudentLoad{*parsed}).second) {
        return "refused: student " + parsed->text() + " already exists";
    }
    return "ok: student " + parsed->text() + " added";
}

// [snippet:enroll]
// The enroll use case, in four stages: find, decide on copies, commit,
// publish. Takes the raw text of a command such as "enroll S3 CS101" and
// returns the reply line. Unknown or malformed ids are refused before any
// aggregate is touched. Throws only if memory runs out: before the commit,
// the stored aggregates are then unchanged; after it, the change is kept.
std::string Registry::enroll(std::string_view student, std::string_view course) {
    // Stage 1, find. parse returns an optional: empty for malformed text.
    const auto id = domain::StudentId::parse(student);
    const auto code = domain::CourseCode::parse(course);
    // `?:` folds two failures into one: a malformed id cannot be looked up,
    // so it is treated as "not found" (loads_.end()). Otherwise find
    // returns an iterator to the stored entry, or end() if there is none.
    const auto load_it = id ? loads_.find(*id) : loads_.end();
    if (load_it == loads_.end()) return "refused: no student " + std::string{student};
    const auto course_it = code ? courses_.find(*code) : courses_.end();
    if (course_it == courses_.end()) return "refused: no course " + std::string{course};
    // From here on, *id and *code are safe to use: had either optional been
    // empty, the matching early return above would already have happened.

    // Stage 2, decide on copies. Work on copies of both aggregates. If
    // anything throws before the commit, the stored objects are untouched.
    // load_it->second is the stored value in the map entry (->first is the
    // key); `=` here makes a full, independent copy of it.
    domain::StudentLoad load = load_it->second;
    domain::Course target = course_it->second;
    // The domain service changes the two copies, or refuses and leaves
    // them as they were.
    const domain::EnrollDecision decision = domain::enroll(load, target);
    // Collect what the course recorded (none after a refusal). After this
    // the copy holds no events, so the course committed below carries none.
    std::vector<domain::CourseEvent> events = target.take_events();

    // Stage 3, commit both or neither: two moves that cannot throw (the
    // static_asserts near the top of this file check that when it
    // compiles). std::move lets each stored aggregate take over its copy's
    // contents instead of copying them again. After this, `load` and
    // `target` are moved-from and are not used again.
    load_it->second = std::move(load);
    course_it->second = std::move(target);
    // Stage 4, publish. If publish throws now, the change is already kept
    // and the remaining notices are lost; the page's outbox note covers
    // that.
    publish(events);  // only after the change is kept

    // Word the reply from the decision.
    const std::string who = id->text();
    const std::string what = code->text();
    // The switch covers every EnrollStatus, and each case returns, so
    // control never falls out of it.
    switch (decision.status) {
    case domain::EnrollStatus::seated: return "ok: " + who + " enrolled in " + what;
    case domain::EnrollStatus::waitlisted:
        return "ok: " + who + " waitlisted for " + what + " (position " +
               std::to_string(decision.position) + ")";
    case domain::EnrollStatus::already_in_course:
        return "refused: " + who + " is already in " + what;
    case domain::EnrollStatus::at_course_limit:
        return "refused: " + who + " already has " +
               std::to_string(domain::StudentLoad::max_courses) + " courses";
    }
    // Not reached, but without it the compiler would warn that a function
    // returning std::string can reach its end without a return.
    return "refused: " + who + " is already in " + what;  // not reached
}
// [/snippet:enroll]

std::string Registry::drop(std::string_view student, std::string_view course) {
    const auto id = domain::StudentId::parse(student);
    const auto code = domain::CourseCode::parse(course);
    const auto load_it = id ? loads_.find(*id) : loads_.end();
    if (load_it == loads_.end()) return "refused: no student " + std::string{student};
    const auto course_it = code ? courses_.find(*code) : courses_.end();
    if (course_it == courses_.end()) return "refused: no course " + std::string{course};

    domain::StudentLoad load = load_it->second;
    domain::Course target = course_it->second;
    const domain::LeaveResult left = domain::drop(load, target);
    std::vector<domain::CourseEvent> events = target.take_events();
    load_it->second = std::move(load);
    course_it->second = std::move(target);
    publish(events);

    switch (left) {
    case domain::LeaveResult::left_seat: return "ok: " + id->text() + " left " + code->text();
    case domain::LeaveResult::left_waitlist:
        return "ok: " + id->text() + " left the waitlist for " + code->text();
    case domain::LeaveResult::not_in_course:
        return "refused: " + id->text() + " is not in " + code->text();
    }
    return "refused: " + id->text() + " is not in " + code->text();  // not reached
}

std::string Registry::load(std::string_view student) const {
    const auto id = domain::StudentId::parse(student);
    const auto found = id ? loads_.find(*id) : loads_.end();
    if (found == loads_.end()) return "refused: no student " + std::string{student};
    return "ok: " + id->text() + " has " + std::to_string(found->second.courses().size()) +
           " of " + std::to_string(domain::StudentLoad::max_courses) +
           " courses: " + join_ids(found->second.courses());
}

std::string Registry::report(std::string_view course) const {
    const auto code = domain::CourseCode::parse(course);
    const auto found = code ? courses_.find(*code) : courses_.end();
    if (found == courses_.end()) return "refused: no course " + std::string{course};
    const domain::Course& target = found->second;
    std::ostringstream out;
    out << "ok: " << target.code().text() << ' ' << target.title() << ", "
        << target.seated().size() << '/' << target.capacity() << " seats taken\n"
        << "  seated: " << join_ids(target.seated()) << '\n'
        << "  waitlist: " << join_ids(target.waitlist());
    return out.str();
}

// [snippet:publish]
// Turns each recorded event into one notification line, in the order the
// events happened. The events are read through a const reference, so
// nothing is copied and nothing is changed. Overloaded (defined at the top
// of this file) is a small struct that inherits from all the lambdas it is
// given, so one object has three call operators, one per event type.
void Registry::publish(const std::vector<domain::CourseEvent>& events) {
    for (const domain::CourseEvent& event : events) {
        // std::visit looks at which type the variant holds right now and
        // calls the lambda whose parameter type matches it: a StudentSeated
        // goes to the first lambda, and so on. If a lambda were missing for
        // one of the three types, this line would not compile. Each lambda
        // captures `this` so it can reach out_, the registry's stream;
        // *out_ is that stream.
        std::visit(Overloaded{
                       [this](const domain::StudentSeated& e) {
                           *out_ << "notify " << e.student.text() << ": you have a seat in "
                                 << e.course.text() << '\n';
                       },
                       [this](const domain::StudentWaitlisted& e) {
                           *out_ << "notify " << e.student.text() << ": you are number "
                                 << e.position << " on the waitlist for " << e.course.text()
                                 << '\n';
                       },
                       [this](const domain::StudentPromoted& e) {
                           *out_ << "notify " << e.student.text()
                                 << ": a seat opened; you are enrolled in " << e.course.text()
                                 << '\n';
                       },
                   },
                   event);  // the second argument: the variant to look inside
    }
}
// [/snippet:publish]

}  // namespace app
