#include "types.hpp"

#include <cstdio>

namespace library {

std::string format_date(Date day) {
    const std::chrono::year_month_day ymd{day};
    char text[16];
    std::snprintf(text, sizeof text, "%04d-%02u-%02u", static_cast<int>(ymd.year()),
                  static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
    return text;
}

std::string format_cents(Cents cents) {
    const char* sign = cents < 0 ? "-" : "";
    const Cents positive = cents < 0 ? -cents : cents;
    char text[32];
    std::snprintf(text, sizeof text, "%s%lld.%02lld", sign,
                  static_cast<long long>(positive / 100), static_cast<long long>(positive % 100));
    return text;
}

}  // namespace library
