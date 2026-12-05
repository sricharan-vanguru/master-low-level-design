#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace memfs {

// [snippet:error]
// Why an operation was refused. Every refusal carries one of these codes,
// so a test (or a shell) can react to the kind of problem, and a sentence
// in plain words for a person to read.
enum class Error {
    none,             // not a refusal: reported only by a Result that worked
    invalid_path,     // not an absolute path, a bad name, or ".." above the root
    not_found,        // a name on the path does not exist
    not_a_directory,  // a file was found where a directory was needed
    is_a_directory,   // a directory was found where a file was needed
    already_exists,   // the new name is taken (mv never replaces anything)
    not_empty,        // rm of a directory that still has children, without the recursive flag
    into_itself,      // mv of a directory into itself or into one of its own descendants
    is_root,          // the root cannot be removed or moved
    quota_exceeded,   // step 2: the change would put a directory over its quota
    invalid_pattern,  // step 2: a search pattern that is empty or holds '/'
};
// [/snippet:error]

[[nodiscard]] constexpr std::string_view to_string(Error error) noexcept {
    switch (error) {
        case Error::none: return "none";
        case Error::invalid_path: return "invalid path";
        case Error::not_found: return "not found";
        case Error::not_a_directory: return "not a directory";
        case Error::is_a_directory: return "is a directory";
        case Error::already_exists: return "already exists";
        case Error::not_empty: return "not empty";
        case Error::into_itself: return "into itself";
        case Error::is_root: return "is root";
        case Error::quota_exceeded: return "quota exceeded";
        case Error::invalid_pattern: return "invalid pattern";
    }
    return "?";
}

// A refusal: the code, and the reason in words (for example
// "'notes' does not exist in /docs").
struct Failure {
    Error error;
    std::string reason;
};

// The value of a command that worked. It carries nothing; it only lets
// commands and queries share one Result type.
struct Done {};

// [snippet:result]
// What an operation gives back: either the value it produced, or the
// Failure that says why it refused. C++23 has std::expected for this; the
// examples use C++20, so this is a small stand-in built on std::variant.
// The two constructors are deliberately not explicit, so a function can
// write `return Failure{...};` or `return value;` and both become a Result.
// [[nodiscard]] makes the compiler warn when a caller ignores a Result,
// which is how refusals usually get lost.
template <typename T>
class [[nodiscard]] Result {
public:
    Result(T value) : outcome_(std::move(value)) {}
    Result(Failure failure) : outcome_(std::move(failure)) {}

    [[nodiscard]] bool ok() const noexcept { return std::holds_alternative<T>(outcome_); }

    // Error::none when the operation worked, so tests can compare codes
    // without checking ok() first.
    [[nodiscard]] Error error() const noexcept {
        // std::get_if gives a pointer to the Failure, or nullptr when the
        // variant holds a value instead.
        const Failure* failure = std::get_if<Failure>(&outcome_);
        return failure != nullptr ? failure->error : Error::none;
    }
    // A copy, "" when the operation worked. A copy (not a std::string_view)
    // so that `fs.rm(p).reason()` stays valid after the Result is gone.
    [[nodiscard]] std::string reason() const {
        const Failure* failure = std::get_if<Failure>(&outcome_);
        return failure != nullptr ? failure->reason : std::string{};
    }

    // Only call these after checking ok() (value) or !ok() (failure):
    // std::get throws std::bad_variant_access if the other one is held.
    // The & and && after the parentheses choose by what the Result is: a
    // named Result (&) lends a reference to its value; a temporary one
    // (&&), as in `fs.read(p).value()`, moves the value out, so the caller
    // never holds a reference into a Result that has been destroyed.
    [[nodiscard]] const T& value() const& { return std::get<T>(outcome_); }
    [[nodiscard]] T& value() & { return std::get<T>(outcome_); }
    [[nodiscard]] T value() && { return std::get<T>(std::move(outcome_)); }
    [[nodiscard]] const Failure& failure() const { return std::get<Failure>(outcome_); }

private:
    std::variant<T, Failure> outcome_;
};
// [/snippet:result]

// A command (mkdir, write, mv, rm) has nothing to return but success.
using Status = Result<Done>;

}  // namespace memfs
