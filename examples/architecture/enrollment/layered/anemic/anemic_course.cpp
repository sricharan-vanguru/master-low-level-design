#include "anemic_course.hpp"

#include <algorithm>
#include <iterator>

namespace anemic {

// [snippet:anemic-impl]
// The same three rules as domain::Course::enroll, but written in a free
// function outside the data: refuse duplicates, take a free seat, or join
// the waitlist. A refusal simply returns, so the caller cannot tell what
// happened. This function on its own is correct.
void enroll(CourseRecord& course, const std::string& student) {
    if (std::ranges::find(course.seated, student) != course.seated.end()) return;
    if (std::ranges::find(course.waitlist, student) != course.waitlist.end()) return;
    if (std::ssize(course.seated) < course.capacity) {
        course.seated.push_back(student);
    } else {
        course.waitlist.push_back(student);
    }
}

// FLAWED: the later use case. It edits both lists directly instead of
// going through enroll, so none of enroll's checks run.
void move_to_section(CourseRecord& from, CourseRecord& to, const std::string& student) {
    // std::erase (C++20) removes every element equal to `student` from the
    // vector. If the student was not seated in `from`, it removes nothing,
    // and the next line still adds them to `to`. It also never promotes
    // the first student waiting for `from`, so that seat stays empty.
    std::erase(from.seated, student);
    // The bug the test shows: `to` may already be full, so this can seat
    // more students than its capacity, skip ahead of everyone on its
    // waitlist, or list a student who is already there a second time.
    to.seated.push_back(student);  // forgot the capacity, the waitlist, and duplicates
}
// [/snippet:anemic-impl]

}  // namespace anemic
