#include "ids.hpp"

#include <algorithm>

namespace domain {

namespace {

bool is_digit(char c) { return c >= '0' && c <= '9'; }
bool is_capital(char c) { return c >= 'A' && c <= 'Z'; }

}  // namespace

std::optional<StudentId> StudentId::parse(std::string_view text) {
    if (text.size() < 2 || text.size() > 7 || text.front() != 'S') return std::nullopt;
    if (!std::all_of(text.begin() + 1, text.end(), is_digit)) return std::nullopt;
    return StudentId{std::string{text}};
}

std::optional<CourseCode> CourseCode::parse(std::string_view text) {
    if (text.size() < 5 || text.size() > 7) return std::nullopt;
    const std::size_t letters = text.size() - 3;
    if (!std::all_of(text.begin(), text.begin() + letters, is_capital)) return std::nullopt;
    if (!std::all_of(text.end() - 3, text.end(), is_digit)) return std::nullopt;
    return CourseCode{std::string{text}};
}

}  // namespace domain
