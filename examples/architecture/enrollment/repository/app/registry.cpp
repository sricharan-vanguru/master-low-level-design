#include "registry.hpp"

#include <memory>
#include <optional>
#include <sstream>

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

std::string Registry::add_course(std::string_view code, int capacity, const std::string& title) {
    const std::optional<domain::CourseCode> parsed = domain::CourseCode::parse(code);
    if (!parsed) return "refused: " + std::string{code} + " is not a course code";
    if (capacity < 1) return "refused: a course needs at least one seat";
    const std::unique_ptr<store::UnitOfWork> work = storage_->begin();
    if (work->courses().find(*parsed)) return "refused: course " + parsed->text() + " already exists";
    work->courses().add(domain::Course{*parsed, title, capacity});
    work->commit();
    return "ok: course " + parsed->text() + " added";
}

std::string Registry::add_student(std::string_view id) {
    const std::optional<domain::StudentId> parsed = domain::StudentId::parse(id);
    if (!parsed) return "refused: " + std::string{id} + " is not a student id";
    const std::unique_ptr<store::UnitOfWork> work = storage_->begin();
    if (work->loads().find(*parsed)) return "refused: student " + parsed->text() + " already exists";
    work->loads().add(domain::StudentLoad{*parsed});
    work->commit();
    return "ok: student " + parsed->text() + " added";
}

// [snippet:enroll]
// The enroll use case, with storage behind interfaces: parse, begin a unit
// of work, find copies, let the domain decide, add the changes, commit,
// publish. Returns the reply line. Throws whatever commit throws (such as
// std::runtime_error from a failed file write); then nothing was kept and
// nothing was published.
std::string Registry::enroll(std::string_view student, std::string_view course) {
    // Malformed text is refused before any storage work starts.
    const auto id = domain::StudentId::parse(student);
    const auto code = domain::CourseCode::parse(course);
    if (!id) return "refused: no student " + std::string{student};
    if (!code) return "refused: no course " + std::string{course};

    // One unit of work for the whole command.
    // `work` is the only owner of the unit of work. Every return below, and
    // any exception, destroys it at the end of this function, and a unit
    // of work destroyed without a commit keeps nothing.
    const std::unique_ptr<store::UnitOfWork> work = storage_->begin();
    // find returns a copy inside an optional; empty means not stored.
    std::optional<domain::StudentLoad> load = work->loads().find(*id);
    if (!load) return "refused: no student " + id->text();
    std::optional<domain::Course> target = work->courses().find(*code);
    if (!target) return "refused: no course " + code->text();

    // The domain changes the two copies (*load and *target are the values
    // inside the optionals), or refuses and leaves them alone.
    const domain::EnrollDecision decision = domain::enroll(*load, *target);
    // Only seated and waitlisted change anything; the other two are refusals.
    const bool changed = decision.status == domain::EnrollStatus::seated ||
                         decision.status == domain::EnrollStatus::waitlisted;
    if (changed) {
        // Take the events first, so the stored copy does not carry them.
        const std::vector<domain::CourseEvent> events = target->take_events();
        work->loads().add(*load);
        work->courses().add(*target);
        // If commit throws, the exception leaves enroll here: publish is
        // skipped, and `work` is destroyed with its changes still pending.
        work->commit();   // both or neither; throws if storage fails
        publish(events);  // only after the change is kept
    }  // a refusal adds nothing, and the unit of work ends without a commit

    // Word the reply. Every case returns; the last line is never reached.
    switch (decision.status) {
    case domain::EnrollStatus::seated: return "ok: " + id->text() + " enrolled in " + code->text();
    case domain::EnrollStatus::waitlisted:
        return "ok: " + id->text() + " waitlisted for " + code->text() + " (position " +
               std::to_string(decision.position) + ")";
    case domain::EnrollStatus::already_in_course:
        return "refused: " + id->text() + " is already in " + code->text();
    case domain::EnrollStatus::at_course_limit:
        return "refused: " + id->text() + " already has " +
               std::to_string(domain::StudentLoad::max_courses) + " courses";
    }
    return "refused: " + id->text() + " is already in " + code->text();  // not reached
}
// [/snippet:enroll]

std::string Registry::drop(std::string_view student, std::string_view course) {
    const auto id = domain::StudentId::parse(student);
    const auto code = domain::CourseCode::parse(course);
    if (!id) return "refused: no student " + std::string{student};
    if (!code) return "refused: no course " + std::string{course};

    const std::unique_ptr<store::UnitOfWork> work = storage_->begin();
    std::optional<domain::StudentLoad> load = work->loads().find(*id);
    if (!load) return "refused: no student " + id->text();
    std::optional<domain::Course> target = work->courses().find(*code);
    if (!target) return "refused: no course " + code->text();

    const domain::LeaveResult left = domain::drop(*load, *target);
    if (left != domain::LeaveResult::not_in_course) {
        const std::vector<domain::CourseEvent> events = target->take_events();
        work->loads().add(*load);
        work->courses().add(*target);
        work->commit();
        publish(events);
    }

    switch (left) {
    case domain::LeaveResult::left_seat: return "ok: " + id->text() + " left " + code->text();
    case domain::LeaveResult::left_waitlist:
        return "ok: " + id->text() + " left the waitlist for " + code->text();
    case domain::LeaveResult::not_in_course:
        return "refused: " + id->text() + " is not in " + code->text();
    }
    return "refused: " + id->text() + " is not in " + code->text();  // not reached
}

// [snippet:queries]
// Queries use a unit of work too, and simply never commit.
// The unit of work here is a temporary: begin() returns a unique_ptr that
// lives only until the end of this statement (the `;`). That is safe
// because find returns a copy, so `found` does not refer to the unit of
// work after it is gone. A malformed id gives std::nullopt, the same as an
// unknown one, so both are refused with the same reply.
std::string Registry::load(std::string_view student) const {
    const auto id = domain::StudentId::parse(student);
    const std::optional<domain::StudentLoad> found =
        id ? storage_->begin()->loads().find(*id) : std::nullopt;
    if (!found) return "refused: no student " + std::string{student};
    return "ok: " + id->text() + " has " + std::to_string(found->courses().size()) + " of " +
           std::to_string(domain::StudentLoad::max_courses) +
           " courses: " + join_ids(found->courses());
}
// [/snippet:queries]

std::string Registry::report(std::string_view course) const {
    const auto code = domain::CourseCode::parse(course);
    const std::optional<domain::Course> found =
        code ? storage_->begin()->courses().find(*code) : std::nullopt;
    if (!found) return "refused: no course " + std::string{course};
    std::ostringstream out;
    out << "ok: " << found->code().text() << ' ' << found->title() << ", "
        << found->seated().size() << '/' << found->capacity() << " seats taken\n"
        << "  seated: " << join_ids(found->seated()) << '\n'
        << "  waitlist: " << join_ids(found->waitlist());
    return out.str();
}

void Registry::publish(const std::vector<domain::CourseEvent>& events) {
    for (const domain::CourseEvent& event : events) {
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
                   event);
    }
}

}  // namespace app
