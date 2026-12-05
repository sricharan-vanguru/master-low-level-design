#pragma once

// PRC-06, snippet 3 reworked: one password policy that checks a password and
// describes itself, used by all four places.
// Ownership: plain values only. Thread safety: the policy is const after
// construction, so it can be read from several threads.

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>

namespace prc_smell_fixed {

// [snippet:fixed]
// The one home for the password rule. A change to the length, or a new
// rule, is made here and nowhere else.
struct PasswordPolicy {
    std::size_t min_length = 8;
    bool needs_digit = true;

    // A message for the first rule the password breaks, or nothing.
    [[nodiscard]] std::optional<std::string> problem(const std::string& password) const {
        if (password.size() < min_length) {
            return "Your password must be at least " + std::to_string(min_length) +
                   " characters.";
        }
        // std::isdigit needs an unsigned char value, hence the cast.
        const auto is_digit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)); };
        if (needs_digit && std::none_of(password.begin(), password.end(), is_digit)) {
            return std::string("Your password must include at least one digit.");
        }
        return std::nullopt;
    }

    // The help text is made from the same numbers, so it cannot drift.
    [[nodiscard]] std::string help() const {
        return "Use " + std::to_string(min_length) + " or more characters" +
               (needs_digit ? ", including at least one digit." : ".");
    }
};

inline constexpr PasswordPolicy site_policy{};

inline std::optional<std::string> signup_problem(const std::string& password) {
    return site_policy.problem(password);
}

inline bool can_change_password(const std::string& old_password,
                                const std::string& new_password) {
    return new_password != old_password && !site_policy.problem(new_password);
}

inline bool import_row_accepted(const std::string& email, const std::string& password) {
    return email.find('@') != std::string::npos && !site_policy.problem(password);
}
// [/snippet:fixed]

}  // namespace prc_smell_fixed
