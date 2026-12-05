#include "tables.hpp"

namespace adapters {

Tables merged(Tables base, const Tables& changes) {
    for (const auto& [code, course] : changes.courses) base.courses.insert_or_assign(code, course);
    for (const auto& [id, load] : changes.loads) base.loads.insert_or_assign(id, load);
    return base;
}

}  // namespace adapters
