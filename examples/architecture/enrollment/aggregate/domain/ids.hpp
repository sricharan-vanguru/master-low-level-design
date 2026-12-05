#pragma once

#include <compare>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace domain {

// [snippet:ids]
// Value objects: two ids are equal when their text is equal, and a value
// that exists is always well formed, because parse is the only way in.
// A value object has no identity of its own: two StudentIds holding "S1"
// are interchangeable, just as two ints holding 7 are. It is small, cheap
// to copy, and never changes after it is made.
class StudentId {
public:
    // "S" followed by one to six digits, such as "S12". Returns the id, or
    // an empty optional (std::nullopt) for any other text: "S", "12",
    // "s1", "S1a", and "S1234567" are all refused. It never throws for bad
    // text; a refusal is an expected answer, so it is a value, not an
    // exception. `static` because it makes a new id rather than asking an
    // existing one. std::string_view lets a caller pass a string literal
    // or part of a longer line without copying it first.
    static std::optional<StudentId> parse(std::string_view text);

    const std::string& text() const { return text_; }
    // `= default` asks the compiler to write the comparison for us: it
    // compares the members, here only text_. operator== gives == and !=;
    // operator<=> (the "spaceship" operator) gives <, <=, > and >=, which
    // std::map and std::set need to keep their keys in order. `friend`
    // lets these free functions see the private text_.
    friend bool operator==(const StudentId&, const StudentId&) = default;
    friend auto operator<=>(const StudentId&, const StudentId&) = default;

private:
    // Private, so code outside the class cannot write StudentId{"oops"}:
    // the only public way to make a new id is parse, which checks first.
    // Copies are still allowed, because a copy of a valid id is valid.
    // The text is taken by value and moved into text_ (no second copy).
    explicit StudentId(std::string text) : text_{std::move(text)} {}
    std::string text_;  // well formed; nothing changes it after construction
};

// The same shape as StudentId, with a different rule for the text. They
// are two separate types on purpose: a function that wants a CourseCode
// cannot be handed a StudentId by mistake, even though both hold a string.
class CourseCode {
public:
    // Two to four capital letters followed by three digits, such as "CS101"
    // or "MATH201". Empty optional for anything else, such as "cs101"
    // (small letters) or "CS-1" (a dash, and too few digits).
    static std::optional<CourseCode> parse(std::string_view text);

    const std::string& text() const { return text_; }
    friend bool operator==(const CourseCode&, const CourseCode&) = default;
    friend auto operator<=>(const CourseCode&, const CourseCode&) = default;

private:
    explicit CourseCode(std::string text) : text_{std::move(text)} {}  // only parse calls this
    std::string text_;
};
// [/snippet:ids]

}  // namespace domain
