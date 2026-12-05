#include "timesheet.hpp"

#include <numeric>
#include <stdexcept>
#include <utility>

namespace {
std::size_t index(Day day) { return static_cast<std::size_t>(day); }
}  // namespace

Timesheet::Timesheet(std::string employee) : employee_{std::move(employee)} {
    if (employee_.empty()) throw std::invalid_argument("timesheet needs an employee name");
}

void Timesheet::add_shift(Day day, int minutes) {
    if (minutes < 1) throw std::invalid_argument("a shift lasts at least one minute");
    int& on_day = minutes_by_day_[index(day)];
    if (minutes > 24 * 60 - on_day) throw std::invalid_argument("more than 24 hours in one day");
    on_day += minutes;
}

int Timesheet::minutes_on(Day day) const { return minutes_by_day_[index(day)]; }

int Timesheet::total_minutes() const {
    return std::accumulate(minutes_by_day_.begin(), minutes_by_day_.end(), 0);
}
