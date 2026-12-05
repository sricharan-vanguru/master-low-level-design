#pragma once

#include <optional>
#include <string_view>

#include "course.hpp"

// Gateways: what the use cases need from the outside, in the use cases'
// terms. They are the hexagonal version's driven ports under the name
// clean architecture gives them, and they belong to the use-cases ring.
namespace use_cases {

// [snippet:gateways]
class CourseGateway {
public:
    virtual ~CourseGateway() = default;

    // Returns false, and stores nothing, if the code is taken.
    virtual bool add(const entities::Course& course) = 0;
    // A copy of the stored course, or nothing if there is none.
    virtual std::optional<entities::Course> find(const entities::CourseCode& code) const = 0;
    // Stores `course`, replacing the one with the same code.
    virtual void save(const entities::Course& course) = 0;

protected:
    CourseGateway() = default;
    CourseGateway(const CourseGateway&) = default;
    CourseGateway& operator=(const CourseGateway&) = default;
};

class StudentGateway {
public:
    virtual ~StudentGateway() = default;

    // Returns false, and stores nothing, if the id is taken.
    virtual bool add(const entities::Student& student) = 0;
    virtual std::optional<entities::Student> find(const entities::StudentId& id) const = 0;

protected:
    StudentGateway() = default;
    StudentGateway(const StudentGateway&) = default;
    StudentGateway& operator=(const StudentGateway&) = default;
};

class Notifier {
public:
    virtual ~Notifier() = default;
    virtual void notify(const entities::StudentId& to, std::string_view text) = 0;

protected:
    Notifier() = default;
    Notifier(const Notifier&) = default;
    Notifier& operator=(const Notifier&) = default;
};
// [/snippet:gateways]

}  // namespace use_cases
