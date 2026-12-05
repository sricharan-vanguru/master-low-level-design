#pragma once

#include <string>

#include "course.hpp"
#include "event.hpp"

namespace app {

// [snippet:enrollment]
// The use cases. It changes the course, then publishes what the course
// recorded. It does not know who listens, or whether they run now or
// later: that depends on the Publisher it is given.
// Owns one Course by value (the example has a single course), and borrows
// the Publisher.
class Enrollment {
public:
    // `publisher` must outlive this object.
    // The course is taken by value and moved in, so the Enrollment owns it.
    Enrollment(domain::Course course, events::Publisher& publisher)
        : course_{std::move(course)}, publisher_{&publisher} {}

    // Each returns a reply starting "ok:" or "refused:". If a synchronous
    // handler throws, the exception comes out of these calls instead, after
    // the course has already changed.
    std::string enroll(const domain::StudentId& student);
    std::string drop(const domain::StudentId& student);
    const domain::Course& course() const { return course_; }

private:
    // Hands every event the course has recorded to the publisher, oldest
    // first.
    void publish_recorded();

    domain::Course course_;
    events::Publisher* publisher_;  // non-owning, never null
};
// [/snippet:enrollment]

}  // namespace app
