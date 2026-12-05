#include "workload.hpp"

namespace workload {

std::vector<std::string> overworked(const std::vector<Timesheet>& weeks) {
    std::vector<std::string> names;
    for (const Timesheet& week : weeks) {
        if (over_limit(week)) names.push_back(week.employee());
    }
    return names;
}

}  // namespace workload
