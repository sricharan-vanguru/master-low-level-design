#pragma once

#include <map>
#include <optional>

#include "gateways.hpp"

namespace adapters {

// Gateway adapters that keep everything in memory, standing in for a
// database. They are the hexagonal version's in-memory adapters.
class MemoryCourses final : public use_cases::CourseGateway {
public:
    bool add(const entities::Course& course) override;
    std::optional<entities::Course> find(const entities::CourseCode& code) const override;
    void save(const entities::Course& course) override;

private:
    std::map<entities::CourseCode, entities::Course> courses_;
};

class MemoryStudents final : public use_cases::StudentGateway {
public:
    bool add(const entities::Student& student) override;
    std::optional<entities::Student> find(const entities::StudentId& id) const override;

private:
    std::map<entities::StudentId, entities::Student> students_;
};

}  // namespace adapters
