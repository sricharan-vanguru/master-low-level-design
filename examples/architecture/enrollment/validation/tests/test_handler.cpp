#include <sstream>
#include <stdexcept>
#include <string>

#include "handler.hpp"
#include "lld_test.hpp"

// [snippet:handler-tests]
// A work function that always throws, with a message no client should
// see. Proves the reply is a bare 500 internal_error and the message goes
// only to the log. std::ostringstream is an output stream that collects
// text in memory, so log.str() shows exactly what was logged.
// `[]() -> api::Reply { throw ...; }` is a lambda that captures nothing;
// `-> api::Reply` names its return type: a body with no return statement
// would otherwise make it void, and answer needs an api::Reply.
LLD_TEST(an_exception_becomes_internal_error_without_its_details) {
    std::ostringstream log;
    const std::string reply =
        app::answer([]() -> api::Reply { throw std::logic_error{"seat index 7 out of range"}; }, log);
    LLD_CHECK_EQ(reply, std::string{"500 {\"error\":\"internal_error\"}"});
    LLD_CHECK_EQ(log.str(), std::string{"internal error: seat index 7 out of range\n"});
}

// Pins every outcome to its status number, so a change to the contract
// cannot slip through unnoticed.
LLD_TEST(each_outcome_has_one_status_code) {
    LLD_CHECK_EQ(api::status_code(api::Outcome::created), 201);
    LLD_CHECK_EQ(api::status_code(api::Outcome::ok), 200);
    LLD_CHECK_EQ(api::status_code(api::Outcome::invalid_request), 400);
    LLD_CHECK_EQ(api::status_code(api::Outcome::not_found), 404);
    LLD_CHECK_EQ(api::status_code(api::Outcome::refused), 409);
    LLD_CHECK_EQ(api::status_code(api::Outcome::internal_error), 500);
}

// The client sends a field named x"y (with a quote mark in it). It is
// reported as unknown_field, and in the JSON the quote is escaped as \"
// so the reply is still valid JSON. In the C++ string literal, each \"
// stands for one quote character and each \\ for one backslash.
LLD_TEST(text_from_the_client_is_escaped_in_the_reply) {
    app::EnrollmentService service;
    std::ostringstream log;
    LLD_CHECK_EQ(app::handle(service, "POST /enroll student=S1&course=CS101&x\"y=1", log),
                 std::string{"400 {\"error\":\"invalid_request\",\"problems\":"
                             "[{\"field\":\"x\\\"y\",\"problem\":\"unknown_field\"}]}"});
}
// [/snippet:handler-tests]
