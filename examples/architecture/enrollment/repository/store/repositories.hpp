#pragma once

#include <memory>
#include <optional>

#include "course.hpp"
#include "ids.hpp"
#include "student_load.hpp"

namespace store {

// [snippet:repositories]
// A repository looks like a collection of one aggregate type, in the
// domain's terms, and hides how the aggregates are stored. It hands out
// copies: change the copy, then add it back. Nothing reaches storage
// until the unit of work that owns the repository commits.
// These are interfaces (abstract classes): every function is `virtual ...
// = 0`, so the class only lists what a repository can do, and each
// storage adapter writes a class that derives from it and fills them in.
// The application calls them through a reference and never learns which
// adapter is behind it.
class CourseRepository {
public:
    // A virtual destructor, so that destroying an adapter through a
    // CourseRepository pointer or reference runs the adapter's destructor.
    virtual ~CourseRepository() = default;

    // A copy of the course as this unit of work sees it, or nothing.
    // Returning by value (inside std::optional) means the caller owns the
    // copy: no pointer into the storage can dangle, and changing the copy
    // changes nothing stored until it is given back with add. An empty
    // optional means "no such course"; it is not an error.
    virtual std::optional<domain::Course> find(const domain::CourseCode& code) const = 0;
    // Records a new or changed course, replacing any with the same code.
    // The repository keeps its own copy; the caller's object is not kept.
    virtual void add(const domain::Course& course) = 0;

    // Protected special members: only derived classes can construct or
    // copy the base part. Outside code cannot copy "a CourseRepository"
    // and slice an adapter down to its interface by accident.
protected:
    CourseRepository() = default;
    CourseRepository(const CourseRepository&) = default;
    CourseRepository& operator=(const CourseRepository&) = default;
};

// The same contract for the other aggregate root, StudentLoad, found by
// its StudentId.
class LoadRepository {
public:
    virtual ~LoadRepository() = default;

    virtual std::optional<domain::StudentLoad> find(const domain::StudentId& student) const = 0;
    virtual void add(const domain::StudentLoad& load) = 0;

protected:
    LoadRepository() = default;
    LoadRepository(const LoadRepository&) = default;
    LoadRepository& operator=(const LoadRepository&) = default;
};
// [/snippet:repositories]

// [snippet:unit-of-work]
// One business transaction. It tracks what was added through its two
// repositories, and commit keeps all of it or none of it. A unit of work
// destroyed without commit keeps nothing.
// That last rule is what makes early returns and exceptions safe: the
// caller does not have to remember to "roll back"; leaving the scope that
// owns the unit of work is the rollback.
class UnitOfWork {
public:
    virtual ~UnitOfWork() = default;

    // The unit's repositories. They are returned by reference: the unit of
    // work owns them, and a reference is valid only while it lives.
    virtual CourseRepository& courses() = 0;
    virtual LoadRepository& loads() = 0;
    // Keeps every change added since the start or the last commit. Throws
    // if the changes could not be kept; then none of them are.
    virtual void commit() = 0;

protected:
    UnitOfWork() = default;
    UnitOfWork(const UnitOfWork&) = default;
    UnitOfWork& operator=(const UnitOfWork&) = default;
};

// Where units of work come from. The application begins one per command.
class Storage {
public:
    virtual ~Storage() = default;

    // The unit of work refers to this storage and must not outlive it.
    // std::unique_ptr: the caller becomes the only owner of the new unit
    // of work, and it is destroyed (keeping nothing, unless committed)
    // when that pointer goes out of scope. It is returned as a pointer to
    // the interface because each storage makes its own derived class.
    virtual std::unique_ptr<UnitOfWork> begin() = 0;

protected:
    Storage() = default;
    Storage(const Storage&) = default;
    Storage& operator=(const Storage&) = default;
};
// [/snippet:unit-of-work]

}  // namespace store
