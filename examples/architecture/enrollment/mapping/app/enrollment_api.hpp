#pragma once

#include <map>
#include <string>
#include <string_view>
#include <utility>

namespace app {

// [snippet:api]
// The application, with one shape at each boundary: requests and views
// for clients, rows for the table, and domain objects in between. Its
// table is a map from course code to stored row, so every request reads
// and writes real rows. To keep the mapping in view, this page leaves
// out the student's course limit from the DDD page.
// It owns the table (rows_) by value. No Course lives here between
// requests: each request reads a row, builds a fresh domain::Course from
// it, uses it, and lets it go when the function returns.
class EnrollmentApi {
public:
    // The starting table, taken by value and moved into rows_, so the
    // caller's map is not copied a second time. `explicit` stops a plain
    // map from turning into an EnrollmentApi by accident.
    explicit EnrollmentApi(std::map<std::string, std::string> rows) : rows_{std::move(rows)} {}

    // "GET /courses/CS101" or "POST /enroll student=S1&course=CS101".
    // Returns the JSON reply; a stored row that cannot be mapped gives an
    // error reply, not an exception.
    // It looks at how the request starts and passes the rest to
    // get_course or post_enroll. Replies it makes itself: unknown_request
    // for any other text, and stored_row_invalid when mapping::to_domain
    // throws std::runtime_error. The other error replies come from the
    // two private functions.
    std::string handle(std::string_view request);

    // The table, for printing and tests: a const reference, so callers can
    // read every row but cannot change one.
    const std::map<std::string, std::string>& rows() const { return rows_; }

private:
    // Read only (const): a GET never changes the table.
    std::string get_course(std::string_view code) const;
    // May rewrite one row, but only when the enrollment changed the course.
    std::string post_enroll(std::string_view query);

    std::map<std::string, std::string> rows_;  // the table: code -> row
};
// [/snippet:api]

}  // namespace app
