#pragma once

#include <map>

#include "course.hpp"

namespace infrastructure {

// [snippet:store]
// Keeps courses and students in memory; it stands in for a database.
// The application uses this concrete class directly: that is the
// coupling the hexagonal architecture page removes.
class MemoryStore {
public:
    // Each returns false, and stores nothing, if the code or id is taken.
    // The parameter is taken by value: the caller's object is copied or
    // moved in, and the store then moves it into its map, so the store
    // owns its own copy of every course and student.
    bool add_course(domain::Course course);
    bool add_student(domain::Student student);

    // Null if there is none. A pointer stays valid until the store is
    // destroyed: std::map never moves its elements. Returning a pointer
    // (not a copy) is what lets the service change the stored course.
    // nullptr is how "not found" is said here, so every caller must check.
    // There are two find_course functions: a non-const one that gives a
    // changeable Course, for enroll and drop, and a const one that gives a
    // read-only Course, chosen when the store is used as const (report asks
    // for it with std::as_const).
    domain::Course* find_course(const domain::CourseCode& code);
    const domain::Course* find_course(const domain::CourseCode& code) const;
    const domain::Student* find_student(const domain::StudentId& id) const;

private:
    // The store owns the data by value, keyed by code and by id.
    std::map<domain::CourseCode, domain::Course> courses_;
    std::map<domain::StudentId, domain::Student> students_;
};
// [/snippet:store]

}  // namespace infrastructure
