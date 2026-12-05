#include "mapping.hpp"

#include <optional>
#include <stdexcept>

namespace mapping {

namespace {

// Turns a list of ids into a list of their texts. A template, so one
// function serves both the seated std::vector and the waitlist std::deque:
// Ids is whichever container type the caller passes.
template <typename Ids>
std::vector<std::string> texts(const Ids& ids) {
    std::vector<std::string> out;
    for (const auto& id : ids) out.push_back(id.text());
    return out;
}

// Enrolls each stored id in turn, through the course's own rule, and
// throws std::runtime_error if an id does not parse or if enroll answers
// anything but `expected` (seated for the seated list, waitlisted for the
// waiting list). The course is changed in place: it is passed by reference.
void replay(domain::Course& course, const std::vector<std::string>& students,
            domain::JoinResult expected) {
    for (const std::string& text : students) {
        const std::optional<domain::StudentId> student = domain::StudentId::parse(text);
        if (!student) throw std::runtime_error{"stored course holds a bad id: " + text};
        if (course.enroll(*student) != expected) {
            throw std::runtime_error{"stored course " + course.code().text() + " breaks its rules"};
        }
    }
}

}  // namespace

// [snippet:mapping-rules]
// Domain -> record. The course is only read, through its const getters.
// The braces fill the record's fields in the order they are declared:
// code, title, capacity, seated, waiting. texts (a helper above) copies
// each id's text into a std::vector<std::string>, so the record owns
// plain strings and no longer depends on the Course.
persistence::CourseRecord to_record(const domain::Course& course) {
    return persistence::CourseRecord{course.code().text(), course.title(), course.capacity(),
                                     texts(course.seated()), texts(course.waitlist())};
}

// Record -> domain. Course's members are private, so this cannot copy the
// lists in. It builds the course the way any other code must: with the
// constructor, then one enroll call per stored student. If the rules give
// a different answer from what the record says, the record is refused.
domain::Course to_domain(const persistence::CourseRecord& record) {
    // parse gives an empty optional for text that is not a course code.
    const std::optional<domain::CourseCode> code = domain::CourseCode::parse(record.code);
    if (!code) throw std::runtime_error{"stored course has a bad code: " + record.code};
    // The constructor throws std::invalid_argument here, which means a
    // caller's bug; a stored course with no seats is bad data instead.
    // So the same check is made first, with std::runtime_error, which is
    // the type EnrollmentApi::handle catches. std::invalid_argument would
    // not be caught there and would end the program.
    if (record.capacity < 1) throw std::runtime_error{"stored course has no seats: " + record.code};
    // *code takes the CourseCode out of the optional; it is known to hold
    // one because of the check above. The constructor gets copies.
    domain::Course course{*code, record.title, record.capacity};
    // Seated students first, in their stored order. While seats are free,
    // each enroll answers seated. One id more than the capacity would be
    // waitlisted instead, and a repeated id already_in_course; either
    // answer makes replay throw.
    replay(course, record.seated, domain::JoinResult::seated);
    // Then the waitlist, in line order. Each must answer waitlisted, which
    // happens only when every seat is taken: someone stored as waiting
    // while a seat was free would be seated instead, and is refused.
    replay(course, record.waiting, domain::JoinResult::waitlisted);
    // Each enroll above also recorded an event (StudentSeated or
    // StudentWaitlisted). take_events hands them over and empties the
    // course's list; the returned list is not kept, so they are dropped.
    course.take_events();  // rebuilding is not news
    return course;  // by value: the local course is moved out (or built in place), not copied
}

// Domain -> view. The two lists become their sizes, so no id can reach a
// client. course.seated().size() is a std::size_t, the view's type for counts.
api::CourseView to_view(const domain::Course& course) {
    return api::CourseView{course.code().text(), course.title(), course.capacity(),
                           course.seated().size(), course.waitlist().size()};
}

// Domain result -> reply. The switch picks the status word for each
// JoinResult. For waitlisted it also reads the waitlist length: enroll has
// just put the student at the back, so the length is their position,
// counting from 1. The other replies leave position at 0, which to_json
// leaves out.
api::EnrollReply to_reply(domain::JoinResult result, const domain::Course& course) {
    switch (result) {
        case domain::JoinResult::seated: return api::EnrollReply{"seated"};
        case domain::JoinResult::waitlisted:
            return api::EnrollReply{"waitlisted", course.waitlist().size()};
        case domain::JoinResult::already_in_course: break;  // goes on to the return below
    }
    // Reached for already_in_course. Returning after the switch, not inside
    // it, also gives the function a return on every path, which keeps the
    // compiler from warning that control could reach the end.
    return api::EnrollReply{"already_in_course"};
}
// [/snippet:mapping-rules]

}  // namespace mapping
