#include <iostream>
#include <string_view>

#include "handler.hpp"

// [snippet:main]
int main() {
    // The service owns all stored data. Two students exist; no courses
    // yet. `*` takes the id out of the optional that parse returns.
    app::EnrollmentService service;
    service.add_student(*domain::StudentId::parse("S1"));
    service.add_student(*domain::StudentId::parse("S2"));

    // Request text is not URL-encoded here, so titles hold plain spaces.
    // One request for each kind of answer: created, a 400 with four
    // problems, a 400 for capacity 0, a 409 for a taken code, seated,
    // waitlisted (CS101 has one seat), already_in_course, a 400 for a
    // repeated and a missing field, two 404s, and an unknown route.
    constexpr std::string_view requests[] = {
        "POST /courses code=CS101&title=Software Design&capacity=1",
        "POST /courses code=cs101&title=&capacity=two&room=B12",
        "POST /courses code=MA101&title=Linear Algebra&capacity=0",
        "POST /courses code=CS101&title=Software Design Again&capacity=30",
        "POST /enroll student=S1&course=CS101",
        "POST /enroll student=S2&course=CS101",
        "POST /enroll student=S2&course=CS101",
        "POST /enroll student=S2&student=S1",
        "POST /enroll student=S7&course=CS101",
        "POST /enroll student=S1&course=PH101",
        "DELETE /courses/CS101",
    };
    // handle is the single entry point; the log goes to std::cerr, so the
    // standard output shows only requests and replies.
    for (const std::string_view request : requests) {
        std::cout << "> " << request << '\n' << app::handle(service, request, std::cerr) << '\n';
    }
}
// [/snippet:main]
