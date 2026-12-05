#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "course.hpp"
#include "ids.hpp"

// The words on the screen, shared by all three versions so that their
// output can be compared. Which class calls these is what differs.
namespace text {

// [snippet:text]
// Plain functions: each takes what it needs to word one thing and returns
// new text. None of them changes the course, prints anything, or keeps
// state, which is why all three versions can share them.

// The whole screen as three lines, read fresh from the course each time:
//   "CS101 Software Design, 1 of 2 seats taken"
//   "  seated:  S1"           (ids in seat order, or "none")
//   "  waiting: none"         (ids in waitlist order, or "none")
std::vector<std::string> screen(const domain::Course& course);

// The message after an enroll, chosen from the course's answer:
// "S1 has a seat", "S3 is waiting, position 1" (the place is found by
// looking the student up in the course's waitlist), or
// "S2 is already in CS101".
std::string enrolled(const domain::StudentId& student, domain::JoinResult result,
                     const domain::Course& course);
// The message after a drop: "S1 left CS101", "S3 left the waitlist", or
// "S7 is not in CS101".
std::string dropped(const domain::StudentId& student, domain::LeaveResult result,
                    const domain::Course& course);
// Error messages for input that never reaches the model, such as
// "'s9' is not a student id, such as S1". std::string_view is a cheap,
// read-only view of text owned by someone else; the result is a new string.
std::string not_a_student_id(std::string_view typed);
std::string unknown_command(std::string_view typed);

// A typed line, split at the first space: "enroll S1" is {"enroll", "S1"}.
// With no space at all, the whole line is the command and the argument is
// empty: "list" is {"list", ""}. Only the first space splits, so
// "enroll S1 S2" is {"enroll", "S1 S2"}. Both parts are copies, so they
// stay valid after the typed line is gone.
struct Typed {
    std::string command;
    std::string argument;
};
Typed split(std::string_view line);
// [/snippet:text]

}  // namespace text
