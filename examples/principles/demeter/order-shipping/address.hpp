#pragma once

#include <string>

// Plain values shared by both designs. Reading their fields is not a
// Law of Demeter problem: they are data, not objects with behaviour.
struct Address {
    std::string name;
    std::string street;
    std::string postcode;
    std::string country;
};

struct Label {
    std::string to;
    std::string street;
    std::string postcode;
    std::string country;
    bool priority = false;
};

inline std::string to_text(const Label& label) {
    return (label.priority ? "PRIORITY " : "") + label.to + ", " + label.street + ", " +
           label.postcode + " " + label.country;
}
