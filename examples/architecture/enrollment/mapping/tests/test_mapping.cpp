#include <stdexcept>
#include <string>

#include "lld_test.hpp"
#include "mapping.hpp"

// [snippet:mapping-tests]
// The helpers LLD_TEST, LLD_CHECK, LLD_CHECK_EQ, and LLD_CHECK_THROWS come
// from lld_test.hpp. LLD_CHECK_THROWS(expression, type) fails unless the
// expression throws an exception of that type.
// *domain::CourseCode::parse("CS101") takes the value out of the optional
// that parse returns; the test text is known to be valid, so it is not empty.

// A one-seat course with S1 seated and S2 waiting goes to a record and
// back. Proves no field, seated or waiting, is lost or reordered.
LLD_TEST(a_course_survives_the_trip_to_a_record_and_back) {
    domain::Course course{*domain::CourseCode::parse("CS101"), "Software Design", 1};
    course.enroll(*domain::StudentId::parse("S1"));
    course.enroll(*domain::StudentId::parse("S2"));
    const domain::Course back = mapping::to_domain(mapping::to_record(course));
    // Every field, so a field a mapping function forgets is caught here.
    LLD_CHECK(back.code() == course.code());
    LLD_CHECK_EQ(back.title(), course.title());
    LLD_CHECK_EQ(back.capacity(), course.capacity());
    LLD_CHECK(back.seated() == course.seated());
    LLD_CHECK(back.waitlist() == course.waitlist());
}

// Two records the rules could never produce: two students seated in one
// seat, and an id that is not a StudentId. Proves to_domain refuses both
// with std::runtime_error, the type the application catches.
LLD_TEST(a_record_that_breaks_a_rule_is_refused) {
    const persistence::CourseRecord crowded{"CS101", "Software Design", 1, {"S1", "S2"}, {}};
    LLD_CHECK_THROWS(mapping::to_domain(crowded), std::runtime_error);
    const persistence::CourseRecord bad_id{"CS101", "Software Design", 1, {"student1"}, {}};
    LLD_CHECK_THROWS(mapping::to_domain(bad_id), std::runtime_error);
}

// S1 seated, S2 waiting. Proves the JSON a client gets has the counts
// 1 and 1, and that neither "S1" nor "S2" appears in it.
LLD_TEST(the_view_has_counts_and_no_ids) {
    domain::Course course{*domain::CourseCode::parse("CS101"), "Software Design", 1};
    course.enroll(*domain::StudentId::parse("S1"));
    course.enroll(*domain::StudentId::parse("S2"));
    LLD_CHECK_EQ(api::to_json(mapping::to_view(course)),
                 // Two string literals side by side are joined into one.
                 std::string{"{\"code\":\"CS101\",\"title\":\"Software Design\",\"capacity\":1,"
                             "\"seats_taken\":1,\"waiting\":1}"});
}

// S1 takes the only seat, S2 waits first in line. Proves the replies are
// {"status":"seated"} with no position, and "waitlisted" with position 1.
LLD_TEST(the_reply_says_where_the_student_went) {
    domain::Course course{*domain::CourseCode::parse("CS101"), "Software Design", 1};
    const domain::JoinResult first = course.enroll(*domain::StudentId::parse("S1"));
    const domain::JoinResult second = course.enroll(*domain::StudentId::parse("S2"));
    LLD_CHECK_EQ(api::to_json(mapping::to_reply(first, course)), std::string{"{\"status\":\"seated\"}"});
    LLD_CHECK_EQ(api::to_json(mapping::to_reply(second, course)),
                 std::string{"{\"status\":\"waitlisted\",\"position\":1}"});
}
// [/snippet:mapping-tests]
