#pragma once

#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

// [snippet:logger]
// The interface: something that accepts one message at a time. Code that
// logs depends only on this, never on which kind of logger it was given.
class Logger {
public:
    // Virtual, so deleting a logger through a Logger pointer (for
    // example from a std::unique_ptr<Logger>) runs the right destructor.
    virtual ~Logger() = default;
    // `= 0` makes it pure virtual: Logger has no log of its own, and each
    // concrete logger must supply one. string_view lets the caller pass
    // a string or a literal without making a copy.
    virtual void log(std::string_view message) = 0;

protected:
    // Protected, so only derived classes can construct or copy a Logger.
    // Code cannot assign one Logger& to another, which would copy only the
    // Logger part of two different loggers (slicing).
    Logger() = default;
    Logger(const Logger&) = default;
    Logger& operator=(const Logger&) = default;
};

// The Null Object: a real Logger whose log does nothing. It has no data,
// so every NullLogger behaves the same way. `final` means no class can
// derive from it; there is nothing to extend. The parameter name is
// commented out because the body never uses it, which keeps the compiler
// from warning about an unused parameter.
class NullLogger final : public Logger {
public:
    void log(std::string_view /*message*/) override {}  // empty body: discard the message
};

// Keeps every message, for tests and for showing them later.
class MemoryLogger final : public Logger {
public:
    // Copies the message into a new std::string at the end of messages_:
    // the string_view only borrows the caller's text, so it must be copied
    // to be kept.
    void log(std::string_view message) override;
    const std::vector<std::string>& messages() const;

private:
    std::vector<std::string> messages_;
};

// Writes each message on its own line, after a prefix.
class StreamLogger final : public Logger {
public:
    // Borrows out, which must outlive this logger.
    StreamLogger(std::ostream& out, std::string prefix);
    // Writes prefix_, then the message, then a newline, to out.
    void log(std::string_view message) override;

private:
    // A pointer rather than a reference member, so the class stays
    // assignable; the constructor takes a reference, so it is never null.
    std::ostream* out_;  // never null
    std::string prefix_;
};
// [/snippet:logger]
