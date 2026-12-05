#include <iostream>
#include <map>
#include <string>
#include <string_view>

#include "enrollment_api.hpp"

// [snippet:main]
int main() {
    // The table as an older version of the program left it: CS101 was
    // written before waitlists existed, in version 1 of the row format.
    // The outer braces call the constructor; the inner ones build the
    // std::map from {key, row} pairs. MA101 has empty seated and waiting
    // fields, hence the "||" at the end.
    app::EnrollmentApi api{{
        {"CS101", "1|CS101|Software Design|2|S1"},
        {"MA101", "2|MA101|Linear Algebra|30||"},
    }};

    // The requests to send, in order: a plain array of string_views. Each
    // points at a string literal, which lasts for the whole program, so
    // the array can be constexpr (fixed when the program is compiled).
    constexpr std::string_view requests[] = {
        "GET /courses/CS101",
        "POST /enroll student=S2&course=CS101",
        "POST /enroll student=S3&course=CS101",
        "POST /enroll student=S3&course=CS101",
        "POST /enroll student=S4",
        "POST /enroll student=s4&course=CS101",
        "POST /enroll student=S4&course=PH101",
        "GET /courses/CS101",
    };
    // Each request goes through handle, the one entry point, and its reply
    // is printed under it. The api object keeps its table between calls,
    // so later requests see the rows that earlier ones wrote.
    for (const std::string_view request : requests) {
        std::cout << "> " << request << '\n' << api.handle(request) << '\n';
    }

    std::cout << "--- stored rows ---\n";
    // Each map entry is a key/value pair; `const auto& [code, row]` names
    // its two halves (a structured binding). A std::map keeps its keys
    // sorted, so CS101 prints before MA101. Only the row is printed.
    for (const auto& [code, row] : api.rows()) std::cout << row << '\n';
}
// [/snippet:main]
