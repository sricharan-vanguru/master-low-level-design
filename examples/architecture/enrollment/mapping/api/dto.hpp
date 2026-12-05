#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace api {

// [snippet:dtos]
// Shapes for the outside world: plain structs with no rules and no
// behaviour, only the fields a client sends or receives. Text stays text
// here; the application turns it into domain values.
// These are data transfer objects (DTOs). Every member is public and any
// value is allowed, because a DTO only carries data across a boundary;
// it promises nothing about whether that data makes sense. This header
// includes no domain header, so the API library builds without the domain.

// What the client sent in "POST /enroll student=S1&course=CS101". Both
// fields are the raw text, which may be wrong ("s1", "", "PH999"): the
// application parses student into a domain::StudentId later, and that
// step can refuse it. Keeping it as text here means the request can be
// read before anyone decides whether it is valid.
struct EnrollRequest {
    std::string student;
    std::string course;
};

// What the client is told after an enrollment request. status is a word
// the client can test for; position is only meaningful for "waitlisted".
// The `= 0` gives the member a default, so EnrollReply{"seated"} sets
// status and leaves position at 0, and to_json then leaves position out.
struct EnrollReply {
    std::string status;         // "seated", "waitlisted", "already_in_course", ...
    std::size_t position = 0;   // place on the waitlist, from 1, when waitlisted
};

// What a client may see of a course: counts, not the students' ids.
// The domain Course holds the lists of ids; mapping::to_view copies only
// their sizes into seats_taken and waiting. Leaving the ids out is an API
// decision made once, here, in the type: no JSON writer can leak a field
// that the view does not have.
struct CourseView {
    std::string code;
    std::string title;
    int capacity = 0;
    std::size_t seats_taken = 0;
    std::size_t waiting = 0;
};
// [/snippet:dtos]

// [snippet:wire]
// Reads "student=S1&course=CS101". A missing field gives std::nullopt;
// the values themselves are not checked here.
// The query is split at each '&' into key=value pairs. Pairs without an
// '=' and keys other than student and course are skipped; if a key comes
// twice, the last value wins. Only "is each field there?" is answered:
// "student=s4&course=CS101" parses fine, and the application refuses the
// "s4" afterwards. The result is std::optional<EnrollRequest>: a box that
// holds a request, or is empty when a field is missing. std::string_view
// is a read-only window onto text owned by the caller, so the query is
// not copied; the request that comes back owns copies of the two values.
std::optional<EnrollRequest> parse_enroll_request(std::string_view query);

// Write a DTO as one line of JSON. They never fail and never throw for
// bad data (only if memory runs out). The reply writes "position" only
// when it is not 0, so a seated reply is just {"status":"seated"}. Text
// fields are put in double quotes, and a quote mark or backslash inside
// the text gets a backslash in front of it.
// Two functions share one name (overloading): the compiler picks the one
// whose parameter type matches the argument.
std::string to_json(const EnrollReply& reply);
std::string to_json(const CourseView& view);
// [/snippet:wire]

}  // namespace api
