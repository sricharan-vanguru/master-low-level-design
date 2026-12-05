#include <stdexcept>
#include <string>

#include "enrollment_service.hpp"
#include "lld_test.hpp"

namespace {

domain::StudentId student(const char* text) { return *domain::StudentId::parse(text); }
domain::CourseCode code(const char* text) { return *domain::CourseCode::parse(text); }

}  // namespace

// [snippet:service-tests]
// student("S1") and code("CS101") are helpers above that parse known-good
// text into domain ids. Commands are written as brace lists, such as
// {code("CS101"), "Software Design", 1}, which fill a CreateCourse's
// fields in order: code, title, capacity. The service is called directly,
// with no request text and no boundary.
// LLD_CHECK_THROWS(expression, type), also from lld_test.hpp, fails
// unless the expression throws that type of exception.

// One student, one course. Proves the semantic answers come from the
// service: a taken code is refused, and an unknown student or course is
// not_found, with detail saying which.
LLD_TEST(questions_about_stored_data_are_answered_by_the_service) {
    app::EnrollmentService service;
    service.add_student(student("S1"));
    LLD_CHECK(service.create_course({code("CS101"), "Software Design", 1}).outcome ==
              api::Outcome::created);
    LLD_CHECK_EQ(service.create_course({code("CS101"), "Again", 5}).detail,
                 std::string{"course_exists"});
    LLD_CHECK_EQ(service.enroll({student("S9"), code("CS101")}).detail, std::string{"student"});
    LLD_CHECK_EQ(service.enroll({student("S1"), code("PH101")}).detail, std::string{"course"});
}

// S1 joins three courses, the most StudentLoad allows (max_courses is
// 3), and is then refused a fourth. Proves the service passes the
// domain's refusal on as refused with detail at_course_limit.
LLD_TEST(the_domain_refuses_what_its_rules_forbid) {
    app::EnrollmentService service;
    service.add_student(student("S1"));
    // The created replies are not checked here; only enrollment is tested.
    for (const char* text : {"CS101", "MA101", "PH101", "EN101"}) {
        service.create_course({code(text), "Course", 5});
    }
    for (const char* text : {"CS101", "MA101", "PH101"}) {
        LLD_CHECK(service.enroll({student("S1"), code(text)}).outcome == api::Outcome::ok);
    }
    const api::Reply fourth = service.enroll({student("S1"), code("EN101")});
    LLD_CHECK(fourth.outcome == api::Outcome::refused);
    LLD_CHECK_EQ(fourth.detail, std::string{"at_course_limit"});
}

// A CreateCourse with capacity 0, built by hand, never checked by the
// boundary. Proves the Course constructor still refuses it, by throwing
// std::invalid_argument, and that no course was stored.
LLD_TEST(a_command_that_skipped_the_boundary_still_meets_the_invariant) {
    app::EnrollmentService service;
    service.add_student(student("S1"));
    LLD_CHECK_THROWS(service.create_course({code("CS101"), "Software Design", 0}),
                     std::invalid_argument);
    // Nothing was stored.
    LLD_CHECK_EQ(service.enroll({student("S1"), code("CS101")}).detail, std::string{"course"});
}
// [/snippet:service-tests]
