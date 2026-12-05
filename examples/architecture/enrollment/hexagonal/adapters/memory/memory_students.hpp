#pragma once

#include <map>
#include <optional>

#include "student_register.hpp"

namespace adapters {

// A driven adapter: the registered students, kept in memory.
class MemoryStudents final : public core::StudentRegister {
public:
    bool add(const domain::Student& student) override;
    std::optional<domain::Student> find(const domain::StudentId& id) const override;

private:
    std::map<domain::StudentId, domain::Student> students_;
};

}  // namespace adapters
