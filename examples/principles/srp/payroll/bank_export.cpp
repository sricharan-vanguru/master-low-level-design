#include "bank_export.hpp"

#include <stdexcept>

namespace bank_export {

std::string line(std::string_view employee, int cents) {
    if (employee.find_first_of(";\n\r") != std::string_view::npos) {
        throw std::invalid_argument("name cannot be written in the bank format");
    }
    if (cents < 0) throw std::invalid_argument("the bank format has no negative amounts");
    return std::string{employee} + ";" + std::to_string(cents);
}

}  // namespace bank_export
