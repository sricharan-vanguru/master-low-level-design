#pragma once

#include <map>
#include <optional>

#include "course_store.hpp"

namespace adapters {

// [snippet:memory-courses]
// A driven adapter: the course store kept in memory. The program uses
// it today, and the core's tests use it because it is fast and needs
// no setup. A database adapter would implement the same port.
//
// It lives outside the core (namespace adapters) and depends on the
// core's port, never the other way round: the core does not know this
// class exists. `final` and `override` as in the service.
class MemoryCourses final : public core::CourseStore {
public:
    bool add(const domain::Course& course) override;
    std::optional<domain::Course> find(const domain::CourseCode& code) const override;
    void save(const domain::Course& course) override;

private:
    // The stored courses, looked up by code. The map owns each Course by
    // value, so the store's courses live exactly as long as the store.
    std::map<domain::CourseCode, domain::Course> courses_;
};
// [/snippet:memory-courses]

}  // namespace adapters
