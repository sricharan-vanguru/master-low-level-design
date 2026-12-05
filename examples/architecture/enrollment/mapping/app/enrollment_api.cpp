#include "enrollment_api.hpp"

#include <optional>
#include <stdexcept>
#include <utility>

#include "course.hpp"
#include "dto.hpp"
#include "mapping.hpp"
#include "record.hpp"

namespace app {

namespace {

std::string error(std::string_view status) {
    return api::to_json(api::EnrollReply{std::string{status}});
}

}  // namespace

std::string EnrollmentApi::handle(std::string_view request) {
    constexpr std::string_view get = "GET /courses/";
    constexpr std::string_view post = "POST /enroll ";
    try {
        if (request.substr(0, get.size()) == get) return get_course(request.substr(get.size()));
        if (request.substr(0, post.size()) == post) return post_enroll(request.substr(post.size()));
    } catch (const std::runtime_error&) {  // from mapping::to_domain
        return error("stored_row_invalid");
    }
    return error("unknown_request");
}

// [snippet:get]
// "GET /courses/CS101" after handle has cut off the prefix: code is
// "CS101". Replies not_found, stored_row_unreadable, or the course view as
// JSON. If the row is readable but breaks a rule, to_domain throws, and the
// exception leaves this function; handle catches it and replies
// stored_row_invalid. Nothing is written: a GET only reads.
std::string EnrollmentApi::get_course(std::string_view code) const {
    // find looks the code up as a key and gives an iterator (a pointer-like
    // handle) to the entry, or rows_.end() if there is none. The map's key
    // type is std::string, so the view is copied into one for the lookup.
    // The code text is used as is: "cs101" or "PH101" is simply not found.
    const auto row = rows_.find(std::string{code});
    if (row == rows_.end()) return error("not_found");
    // row->second is the stored row text (row->first is the key).
    const std::optional<persistence::CourseRecord> record = persistence::read_row(row->second);
    if (!record) return error("stored_row_unreadable");
    // Read inside out: *record takes the record out of the optional,
    // to_domain rebuilds the Course (and may throw), to_view keeps only the
    // counts, and to_json writes the view. The Course is a temporary that
    // is destroyed at the end of this line.
    // row -> record -> domain -> view: the client never sees the row or the ids.
    return api::to_json(mapping::to_view(mapping::to_domain(*record)));
}
// [/snippet:get]

// [snippet:post]
// "POST /enroll student=S2&course=CS101" after handle has cut off the
// prefix: query is "student=S2&course=CS101". One request goes through
// every boundary in turn, and each early return leaves the table as it
// was. Replies bad_request, not_found, stored_row_unreadable, or the
// enroll result; a row that breaks a rule makes to_domain throw, which
// handle turns into stored_row_invalid.
std::string EnrollmentApi::post_enroll(std::string_view query) {
    // Wire -> request DTO.
    // Empty optional when student= or course= is missing.
    const std::optional<api::EnrollRequest> request = api::parse_enroll_request(query);
    if (!request) return error("bad_request");
    // Request DTO -> domain values.
    // request->student reads a field through the optional. parse refuses
    // text such as "s4" that is not a student id, again with an empty
    // optional: a bad request is expected now and then, so it is a value.
    const std::optional<domain::StudentId> student = domain::StudentId::parse(request->student);
    if (!student) return error("bad_request");
    // The course text is the table's key. `const auto row` makes the
    // iterator itself fixed, but this function is not const, so the row it
    // points at can still be replaced below.
    const auto row = rows_.find(request->course);
    if (row == rows_.end()) return error("not_found");

    // Row -> record -> domain object; the domain decides.
    const std::optional<persistence::CourseRecord> record = persistence::read_row(row->second);
    if (!record) return error("stored_row_unreadable");
    // A fresh Course, owned by this function. It is a working copy: the
    // table only changes if the row is written back below.
    domain::Course course = mapping::to_domain(*record);
    // The rule lives in Course::enroll: seated, waitlisted, or
    // already_in_course. The application does not check seats itself.
    const domain::JoinResult result = course.enroll(*student);
    if (result == domain::JoinResult::already_in_course) {
        return api::to_json(mapping::to_reply(result, course));  // nothing changed, nothing written
    }

    // Domain object -> record -> row, written in the current version.
    // Assigning to row->second replaces the text stored in the map, so a
    // version 1 row comes back as version 2 ("2|...|S1,S2|").
    row->second = persistence::write_row(mapping::to_record(course));

    // Result -> reply DTO.
    // to_reply runs after enroll, so a waitlisted reply reads the new length.
    return api::to_json(mapping::to_reply(result, course));
}
// [/snippet:post]

}  // namespace app
