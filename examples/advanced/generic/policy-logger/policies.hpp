#pragma once

#include "level.hpp"

#include <concepts>
#include <functional>
#include <mutex>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace logging {

// [snippet:concepts]
// A format turns a level and a message into one line, appended to out.
// The logger calls it outside its lock, so under MutexLocked several
// threads may call format at once: a format with state must make that safe.
//
// How to read a concept: `template <typename F> concept LogFormat = ...;`
// is a yes-or-no question about a type F, answered by the compiler. Here
// the answer is yes only if both parts joined by && are true:
//   1. std::default_initializable<F>: an F can be made with no arguments,
//      because the Logger creates its format that way (a plain member).
//   2. the requires-expression: the names inside requires( ... ) are
//      pretend variables, never created; the compiler only checks that
//      the statement in the braces would compile with them. Because
//      `format` is a const reference, F's format member must be const.
// No return type is asked for: the logger ignores whatever format returns.
template <typename F>
concept LogFormat = std::default_initializable<F> &&
                    requires(const F& format, Level level, std::string_view message,
                             std::string& out) { format.format(level, message, out); };

// A sink takes finished lines. It may also have flush(); the logger
// calls it only if it exists.
// Two questions: can an S be moved (the logger's constructor moves the sink
// it is given into itself), and does sink.write(line) compile for a
// non-const sink and a std::string_view? write may change the sink, which
// is why the pretend `sink` is S& and not const S&.
template <typename S>
concept LogSink = std::move_constructible<S> && requires(S& sink, std::string_view line) {
    sink.write(line);
};

// A locking policy has a Guard type: constructing a Guard from the
// policy holds whatever lock the policy has until the Guard is destroyed.
// Three questions, checked left to right:
//   1. can an L be made with no arguments (the logger creates one)?
//   2. `requires { typename L::Guard; }`: does L have a nested type Guard?
//   3. can that Guard be constructed from an L& (a non-const policy)?
// If L has no Guard at all, the answer is simply "no", not a compile error.
template <typename L>
concept LockingPolicy = std::default_initializable<L> && requires { typename L::Guard; } &&
                        std::constructible_from<typename L::Guard, L&>;
// [/snippet:concepts]

// [snippet:formats]
// The two formats. Each appends one line of text to `out` and returns
// nothing. They hold no data, so the same object can be used from several
// threads at once, and an empty struct takes no space inside a Logger.
// The bodies are in policies.cpp, compiled once, not in this header.

// "[warning] disk 91% full": the level's name in brackets, a space, then
// the message exactly as given.
struct PlainFormat {
    void format(Level level, std::string_view message, std::string& out) const;
};

// {"level":"warning","message":"disk 91% full"}, with the message escaped
// so that the line is valid JSON for any UTF-8 message. Bytes that are not
// UTF-8 pass through unchanged.
struct JsonFormat {
    void format(Level level, std::string_view message, std::string& out) const;
};
// [/snippet:formats]

// [snippet:sinks]
// The three sinks. Each has write(std::string_view), which LogSink asks
// for; only StreamSink also has flush().

// Keeps every line in memory: for tests, and for showing the output.
class MemorySink {
public:
    // emplace_back builds a new std::string inside the vector from the
    // view, so the sink keeps its own copy of the characters. It must: the
    // view points into a string the logger destroys right after the call.
    void write(std::string_view line) { lines_.emplace_back(line); }
    [[nodiscard]] const std::vector<std::string>& lines() const noexcept { return lines_; }

private:
    std::vector<std::string> lines_;
};

// Writes each line to a stream it does not own; the stream must outlive
// the sink.
class StreamSink {
public:
    // Stores the stream's address (&out). A pointer, not a reference
    // member, so the sink can be copied and assigned like a plain value; it
    // never deletes the stream. std::cout lives for the whole program.
    explicit StreamSink(std::ostream& out) : out_(&out) {}
    // *out_ is the stream itself: print the line and end it with a newline.
    void write(std::string_view line) { *out_ << line << '\n'; }
    // Pushes any text the stream is still holding in its buffer out now.
    void flush() { out_->flush(); }

private:
    std::ostream* out_;
};

// Passes each line to a function chosen at run time: the one place where
// this compile-time design makes a run-time choice.
// std::function<void(std::string_view)> can hold any callable (here a
// lambda) that takes a string_view and returns nothing; which one is
// decided when the program runs. Calling it costs one indirect call.
class CallbackSink {
public:
    // Takes the function by value, then moves it into the member, so a
    // temporary lambda is moved in rather than copied. See the idiom
    // reference for std::move.
    explicit CallbackSink(std::function<void(std::string_view)> callback)
        : callback_(std::move(callback)) {}
    // Calls the stored function with the line. If the sink was given an
    // empty std::function, this throws std::bad_function_call.
    void write(std::string_view line) { callback_(line); }

private:
    std::function<void(std::string_view)> callback_;
};
// [/snippet:sinks]

// [snippet:locking]
// For a logger used by one thread: the guard does nothing, and the
// compiler removes it.
struct SingleThreaded {
    struct Guard {
        // The parameter has no name because it is not used. It exists so
        // that LockingPolicy's "Guard can be made from an L&" holds.
        explicit Guard(SingleThreaded&) noexcept {}
    };
};

// For a logger shared between threads: one line is written at a time.
// RAII: while a Guard object exists, its thread holds the mutex; any other
// thread that makes a Guard waits in the constructor until it is released.
class MutexLocked {
public:
    class Guard {
    public:
        // Constructing lock_ locks the policy's mutex (waiting if another
        // thread holds it). A nested class may use the enclosing class's
        // private members, so Guard can reach mutex_.
        explicit Guard(MutexLocked& policy) : lock_(policy.mutex_) {}

    private:
        // std::lock_guard unlocks in its destructor, so the mutex is
        // released when the Guard is destroyed, even if an exception is
        // leaving the function that made it.
        std::lock_guard<std::mutex> lock_;
    };

private:
    // A std::mutex cannot be copied or moved, so neither can MutexLocked,
    // nor a Logger that uses it.
    std::mutex mutex_;
};
// [/snippet:locking]

}  // namespace logging
