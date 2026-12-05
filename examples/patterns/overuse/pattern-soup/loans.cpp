#include "loans.hpp"

#include <chrono>
#include <ostream>
#include <string>

std::string to_text(Date date) {
    const std::chrono::year_month_day ymd{date};
    const auto two = [](unsigned value) {
        return (value < 10 ? "0" : "") + std::to_string(value);
    };
    return std::to_string(static_cast<int>(ymd.year())) + '-' +
           two(static_cast<unsigned>(ymd.month())) + '-' + two(static_cast<unsigned>(ymd.day()));
}

void PrintingSender::send(const Reminder& reminder) {
    *out_ << "to " << reminder.to << ": " << reminder.text << '\n';
}
