#include "cli.hpp"

namespace adapters {

namespace {

ExitStatus enroll(core::EnrollmentUseCases& use_cases, const std::string& student,
                  const std::string& course, std::ostream& out) {
    const core::EnrollResult result = use_cases.enroll(student, course);
    using core::EnrollStatus;
    switch (result.status) {
    case EnrollStatus::seated: out << "seated\n"; return ExitStatus::ok;
    case EnrollStatus::waitlisted:
        out << "waitlisted " << result.position << '\n';
        return ExitStatus::ok;
    case EnrollStatus::already_seated: out << "refused already-seated\n"; return ExitStatus::refused;
    case EnrollStatus::already_waitlisted:
        out << "refused already-waitlisted\n";
        return ExitStatus::refused;
    case EnrollStatus::no_such_student: out << "refused no-such-student\n"; return ExitStatus::refused;
    case EnrollStatus::no_such_course: out << "refused no-such-course\n"; return ExitStatus::refused;
    }
    return ExitStatus::refused;  // not reached
}

ExitStatus drop(core::EnrollmentUseCases& use_cases, const std::string& student,
                const std::string& course, std::ostream& out) {
    const core::DropResult result = use_cases.drop(student, course);
    using core::DropStatus;
    switch (result.status) {
    case DropStatus::left_seat:
        out << "left-seat";
        if (result.promoted) out << " promoted " << *result.promoted;
        out << '\n';
        return ExitStatus::ok;
    case DropStatus::left_waitlist: out << "left-waitlist\n"; return ExitStatus::ok;
    case DropStatus::not_in_course: out << "refused not-in-course\n"; return ExitStatus::refused;
    case DropStatus::no_such_course: out << "refused no-such-course\n"; return ExitStatus::refused;
    }
    return ExitStatus::refused;  // not reached
}

}  // namespace

// [snippet:run-cli]
// Picks the command from the arguments and hands it to a helper above
// (enroll or drop), which calls the port, writes one word or phrase to
// `out`, and returns ok or refused. Anything else is a usage error.
ExitStatus run_cli(core::EnrollmentUseCases& use_cases, std::span<const std::string> args,
                   std::ostream& out, std::ostream& err) {
    // The size is checked first, and `&&` stops at the first false, so
    // args[0], args[1], and args[2] are only read when all three exist.
    if (args.size() == 3 && args[0] == "enroll") return enroll(use_cases, args[1], args[2], out);
    if (args.size() == 3 && args[0] == "drop") return drop(use_cases, args[1], args[2], out);
    // Any other command, or the wrong number of arguments: nothing is
    // asked of the core, and nothing is written to `out`.
    err << "usage: enroll <student> <course> | drop <student> <course>\n";
    return ExitStatus::usage;
}
// [/snippet:run-cli]

}  // namespace adapters
