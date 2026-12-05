#include <string>

#include "enrollment_api.hpp"
#include "lld_test.hpp"

// [snippet:api-tests]
// These go through EnrollmentApi::handle, the way a client would, and then
// read the table with rows().at(code), which throws if the key is absent.

// The table holds a version 1 row. S2 is seated, and the row is written
// back as version 2: six fields, S1,S2 seated, an empty waiting field.
LLD_TEST(an_old_row_is_rewritten_in_the_current_version) {
    app::EnrollmentApi api{{{"CS101", "1|CS101|Software Design|2|S1"}}};
    LLD_CHECK_EQ(api.handle("POST /enroll student=S2&course=CS101"),
                 std::string{"{\"status\":\"seated\"}"});
    LLD_CHECK_EQ(api.rows().at("CS101"), std::string{"2|CS101|Software Design|2|S1,S2|"});
}

// S1 is already seated, and the second request has no student. Proves
// neither request writes: the row is still the original version 1 text.
LLD_TEST(a_refused_request_leaves_the_row_alone) {
    app::EnrollmentApi api{{{"CS101", "1|CS101|Software Design|2|S1"}}};
    LLD_CHECK_EQ(api.handle("POST /enroll student=S1&course=CS101"),
                 std::string{"{\"status\":\"already_in_course\"}"});
    LLD_CHECK_EQ(api.handle("POST /enroll course=CS101"), std::string{"{\"status\":\"bad_request\"}"});
    LLD_CHECK_EQ(api.rows().at("CS101"), std::string{"1|CS101|Software Design|2|S1"});
}

// A well-formed row with two students seated in one seat. read_row accepts
// it, to_domain throws, and handle turns that into an error reply instead
// of letting the exception end the program.
LLD_TEST(a_stored_row_that_breaks_a_rule_gives_an_error_reply) {
    app::EnrollmentApi api{{{"CS101", "2|CS101|Software Design|1|S1,S2|"}}};
    LLD_CHECK_EQ(api.handle("GET /courses/CS101"), std::string{"{\"status\":\"stored_row_invalid\"}"});
}
// [/snippet:api-tests]
