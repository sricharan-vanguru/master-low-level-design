#pragma once

#include <optional>

#include "course.hpp"

namespace core {

// [snippet:course-store]
// A driven port: what the core needs from storage, in the core's terms.
// The core owns this interface; storage adapters implement it.
//
// It trades in copies, not pointers into the store, so that an adapter
// for a database, which cannot hand out pointers into its tables, can
// implement it too. The core finds a course, changes the copy, and
// saves it.
//
// Unlike the driving port, this header includes course.hpp: a driven
// port speaks the core's own language, domain::Course, because only the
// core and its storage adapters ever see it.
class CourseStore {
public:
    virtual ~CourseStore() = default;

    // Returns false, and stores nothing, if the code is taken. Takes the
    // course by const reference: the adapter keeps whatever copy it
    // needs, and the caller's object is left as it was.
    virtual bool add(const domain::Course& course) = 0;
    // A copy of the stored course, or nothing if there is none. The
    // std::optional is empty (std::nullopt) for an unknown code. `const`:
    // looking a course up changes nothing in the store.
    virtual std::optional<domain::Course> find(const domain::CourseCode& code) const = 0;
    // Stores `course`, replacing the one with the same code. An adapter
    // that can fail to write, such as a database, reports it by throwing.
    // This is the moment a change made to a copy from find becomes real;
    // a use case that forgets to call it loses the change.
    virtual void save(const domain::Course& course) = 0;

    // As in the driving port: protected, so only an adapter can copy or
    // build the interface part, and nobody slices an adapter by copying
    // a CourseStore&.
protected:
    CourseStore() = default;
    CourseStore(const CourseStore&) = default;
    CourseStore& operator=(const CourseStore&) = default;
};
// [/snippet:course-store]

}  // namespace core
