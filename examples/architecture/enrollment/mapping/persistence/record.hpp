#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace persistence {

// [snippet:record]
// The shape stored in the table: flat, text and numbers only, and
// versioned, so rows written by an older program can still be read.
//   version 2: "2|CS101|Software Design|2|S1,S2|S3"
//   version 1: "1|CS101|Software Design|2|S1,S2"   (before waitlists)
// A title may not contain '|'.
// Fields, in order: version | code | title | capacity | seated | waiting.
// The two lists are ids joined by ','; an empty list is an empty field,
// so a course with nobody waiting ends in '|' ("...|S1,S2|").
// Like the DTOs, this is a plain struct with no rules: it can hold a
// capacity of 0 or two copies of one id. It mirrors the table, not the
// domain, and includes no domain header.
struct CourseRecord {
    // One number shared by all records (static), fixed at compile time
    // (constexpr). The version is not a member: a record in memory is
    // always "current"; the version only exists in the row text.
    static constexpr int current_version = 2;

    std::string code;
    std::string title;
    int capacity = 0;
    std::vector<std::string> seated;   // ids as text, in enrollment order
    std::vector<std::string> waiting;  // ids as text, first in line first
};

// Turns a record into a row. A version 1 record does not exist in memory,
// so writing a row that was read as version 1 upgrades it to version 2.
std::string write_row(const CourseRecord& record);  // always the current version
// Reads either version. Gives std::nullopt if the row is not in the format;
// the values themselves are not checked here.
// "In the format" means: 5 fields starting with "1", or 6 fields starting
// with "2", and a capacity that is a whole number. Whether "S1" is a real
// student id, or whether the seats fit the capacity, is for the domain.
std::optional<CourseRecord> read_row(std::string_view row);
// [/snippet:record]

}  // namespace persistence
