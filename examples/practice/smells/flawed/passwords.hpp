#pragma once

// FLAWED EXAMPLE (PRC-06, snippet 3): an exercise. Compiled to show that it
// builds without warnings; never run as a test. The problem is named on the
// page, in the hidden answer. Reworked in practice/smells/fixed/passwords.hpp.

#include <optional>
#include <string>

namespace prc_smell_flawed {

// [snippet:flawed]
// FLAWED (exercise: find the problem; do not copy).
// Four functions from four files of one web app. Each is short and correct
// on its own.

// signup.cpp: a new account. Returns a message to show, or nothing if the
// password is accepted.
inline std::optional<std::string> signup_problem(const std::string& password) {
    if (password.size() < 8) {
        return "Your password must be at least 8 characters.";
    }
    return std::nullopt;  // accepted
}

// settings.cpp: a user changing their own password.
inline bool can_change_password(const std::string& old_password,
                                const std::string& new_password) {
    return new_password != old_password && new_password.length() >= 8;
}

// import.cpp: accounts loaded from a spreadsheet by an administrator.
inline bool import_row_accepted(const std::string& email, const std::string& password) {
    return email.find('@') != std::string::npos && password.size() > 7;
}

// help.cpp: the text beside every password box.
inline const std::string password_help =
    "Use 8 or more characters, including at least one digit.";
// [/snippet:flawed]

}  // namespace prc_smell_flawed
