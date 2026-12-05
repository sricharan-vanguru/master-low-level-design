#pragma once

#include "gateways.hpp"
#include "input_boundaries.hpp"

namespace use_cases {

// [snippet:enroll-student]
// One use case, one class. Its constructor lists exactly what this use
// case needs: it reads students, reads and writes courses, and notifies.
// It is an "interactor": the class that carries out the enroll use case.
// It implements EnrollStudentInput (the input boundary the controller
// calls), and `final` says no class may derive from it in turn.
// It owns nothing: the gateways and the notifier belong to whoever built
// it (main, in this program), and it only borrows them.
class EnrollStudent final : public EnrollStudentInput {
public:
    // All three must outlive the interactor.
    // The parameters are references, so a caller cannot pass "nothing";
    // the constructor stores their addresses (&students and so on) in
    // pointer members. `const StudentGateway&` means this use case can
    // only call the gateway's const functions, such as find: it can look
    // students up but never add one.
    EnrollStudent(const StudentGateway& students, CourseGateway& courses, Notifier& notifier)
        : students_{&students}, courses_{&courses}, notifier_{&notifier} {}

    // Runs the use case for one request (a student id and a course code)
    // and returns a response saying what happened. A refusal, such as an
    // unknown student, is a status in the response, not an exception.
    // `override` asks the compiler to check that this really replaces the
    // virtual execute declared in EnrollStudentInput.
    EnrollResponse execute(const EnrollRequest& request) override;

private:
    // Pointers rather than reference members, so the class can still be
    // assigned; the constructor sets them from references, so they are
    // never null.
    const StudentGateway* students_;  // non-owning, never null; read only
    CourseGateway* courses_;          // non-owning, never null
    Notifier* notifier_;              // non-owning, never null
};
// [/snippet:enroll-student]

}  // namespace use_cases
