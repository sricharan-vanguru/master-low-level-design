#pragma once

#include <deque>
#include <string>
#include <vector>

// FLAWED on purpose: an anemic domain model, for comparison with
// domain::Course. Not used by the program.
namespace anemic {

// [snippet:anemic]
// The course is only data. Every rule lives in whichever application
// function changes it.
// Where it goes wrong: every member is public, so any code that can see a
// CourseRecord can push into `seated` directly. Nothing in the type
// protects "never more seated than capacity" or "nobody listed twice";
// those promises hold only if every function that touches the lists
// remembers to check them.
struct CourseRecord {
    std::string code;
    std::string title;
    int capacity = 1;
    std::vector<std::string> seated;
    std::deque<std::string> waitlist;
};

// The enrollment use case checks the rules...
// It takes the record by non-const reference and changes it in place.
void enroll(CourseRecord& course, const std::string& student);

// ...and a use case added later, moving a student to another section,
// repeats none of them.
void move_to_section(CourseRecord& from, CourseRecord& to, const std::string& student);
// [/snippet:anemic]

}  // namespace anemic
