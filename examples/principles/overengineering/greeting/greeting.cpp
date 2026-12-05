#include "greeting.hpp"

#include <stdexcept>

// [snippet:greeting-impl]
// Refuse a bad trial first, then build the two parts that vary, then join
// everything in one return statement.
std::string welcome_message(const NewUser& user) {
    if (user.trial_days < 1) {
        throw std::invalid_argument{"a trial lasts at least 1 day"};
    }
    // `?:` picks one of two values. No name: nothing. A name: ", Kim".
    // The two sides have different types ("" is a plain C string, the
    // other a std::string), and the result becomes a std::string.
    const std::string who = user.name.empty() ? "" : ", " + user.name;
    const std::string days = user.trial_days == 1 ? " day." : " days.";  // 1 day, 2 days
    // "Welcome" + who works because `who` is a std::string: adding a C
    // string to a std::string makes a new std::string, and so on left to right.
    return "Welcome" + who + "! Your free trial lasts " + std::to_string(user.trial_days) + days;
}
// [/snippet:greeting-impl]
