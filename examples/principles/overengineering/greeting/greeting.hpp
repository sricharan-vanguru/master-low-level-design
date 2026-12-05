#pragma once

#include <string>

// [snippet:greeting]
// The right-sized version: plain data and one free function. Everything
// a reader needs to check the message against the requirements is in
// welcome_message.
struct NewUser {
    std::string name;  // may be empty
    int trial_days;    // at least 1
};

// For example "Welcome, Kim! Your free trial lasts 14 days."
// Throws std::invalid_argument if trial_days is below 1.
std::string welcome_message(const NewUser& user);
// [/snippet:greeting]
