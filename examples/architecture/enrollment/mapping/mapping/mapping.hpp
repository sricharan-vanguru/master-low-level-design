#pragma once

#include "course.hpp"
#include "dto.hpp"
#include "record.hpp"

namespace mapping {

// [snippet:mapping]
// Each function turns one shape into another; none of them decides
// anything about enrollment. The application calls them in order.
// This is the only header that includes all three shapes: the domain's
// course.hpp, the API's dto.hpp, and storage's record.hpp. Each function
// takes its input by const reference (it only reads it) and returns a new
// value of the other shape, so the two never share memory.

// Domain -> stored shape: copies every field, turning ids into text.
// Never fails: a Course always obeys its rules, so any Course can be stored.
persistence::CourseRecord to_record(const domain::Course& course);

// Rebuilds the course through its root, so a record that breaks a rule
// or holds a bad id is refused. Throws std::runtime_error.
// It throws for: a code that is not a valid CourseCode, a capacity below
// 1, an id that is not a valid StudentId, and lists the rules could not
// have produced (too many seated, a duplicate id, someone waiting while a
// seat is free). The events the replay records are thrown away.
domain::Course to_domain(const persistence::CourseRecord& record);

// Domain -> what a client may see: counts only, never the ids.
api::CourseView to_view(const domain::Course& course);
// The domain's answer to enroll -> what the client is told. Needs the
// course too, to read the new waitlist length for a "waitlisted" reply.
api::EnrollReply to_reply(domain::JoinResult result, const domain::Course& course);
// [/snippet:mapping]

}  // namespace mapping
