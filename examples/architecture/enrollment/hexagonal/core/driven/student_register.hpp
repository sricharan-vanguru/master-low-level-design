#pragma once

#include <optional>

#include "course.hpp"

namespace core {

// A driven port for the registered students.
class StudentRegister {
public:
    virtual ~StudentRegister() = default;

    // Returns false, and stores nothing, if the id is taken.
    virtual bool add(const domain::Student& student) = 0;
    virtual std::optional<domain::Student> find(const domain::StudentId& id) const = 0;

protected:
    StudentRegister() = default;
    StudentRegister(const StudentRegister&) = default;
    StudentRegister& operator=(const StudentRegister&) = default;
};

}  // namespace core
