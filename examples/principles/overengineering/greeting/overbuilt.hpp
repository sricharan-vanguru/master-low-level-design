#pragma once

#include <memory>
#include <string>

// The over-sized version: every step behind an interface, a factory, and
// a configuration object, "in case we need it later". It is correct, and
// it is tested; the cost is in reading and changing it.
namespace overbuilt {

// [snippet:overbuilt]
// Follow the call that builds one greeting: GreetingService::greet asks a
// NameProvider for the name, then a GreetingFormatter for the text. Each
// of those is an interface with exactly one class behind it, made by a
// factory that can make one kind. Everything is correct; none of it varies.

// The input: a user's name (may be empty) and the trial length in days.
struct User {
    std::string name;
    int trial_days;
};

// "In case the name comes from somewhere else one day."
// An interface: `= 0` means each derived class must supply name_of.
// The only one, UserNameProvider, just returns user.name.
class NameProvider {
public:
    virtual ~NameProvider() = default;
    virtual std::string name_of(const User& user) const = 0;

protected:
    // The usual interface boilerplate: protected so that only derived
    // classes can create or copy the base part, which prevents slicing.
    NameProvider() = default;
    NameProvider(const NameProvider&) = default;
    NameProvider& operator=(const NameProvider&) = default;
};

class UserNameProvider final : public NameProvider {
public:
    std::string name_of(const User& user) const override;
};

// Options nobody has asked for; every one has its default.
// The program never sets any of them, so salutation is always "Welcome",
// punctuation always "!", and shout always false.
struct GreetingConfig {
    std::string salutation = "Welcome";
    std::string punctuation = "!";
    bool shout = false;
};

// "In case we need other formats."
// A second interface, again with one implementation. Its format() is the
// only function in this file that does real work.
class GreetingFormatter {
public:
    virtual ~GreetingFormatter() = default;
    virtual std::string format(const std::string& name, int trial_days) const = 0;

protected:
    GreetingFormatter() = default;
    GreetingFormatter(const GreetingFormatter&) = default;
    GreetingFormatter& operator=(const GreetingFormatter&) = default;
};

// Builds the message from a name and a trial length, using its own copy
// of the config. Throws std::invalid_argument if trial_days is below 1.
class DefaultGreetingFormatter final : public GreetingFormatter {
public:
    explicit DefaultGreetingFormatter(GreetingConfig config);
    std::string format(const std::string& name, int trial_days) const override;

private:
    GreetingConfig config_;
};

enum class FormatterKind { standard };  // one kind

// A factory: a function whose job is to choose and create an object. It
// returns a std::unique_ptr, so the caller owns the new formatter. With
// one kind, the choice it makes is always the same.
class GreetingFormatterFactory final {
public:
    static std::unique_ptr<GreetingFormatter> create(FormatterKind kind, GreetingConfig config);
};

// Owns one of each part, through std::unique_ptr, and forwards to them.
class GreetingService final {
public:
    // Takes ownership of both parts. Throws std::invalid_argument if
    // either pointer is null.
    GreetingService(std::unique_ptr<NameProvider> names,
                    std::unique_ptr<GreetingFormatter> formatter);
    // Calls names_->name_of(user), then formatter_->format(...) with that
    // name and user.trial_days, and returns the result.
    std::string greet(const User& user) const;

private:
    std::unique_ptr<NameProvider> names_;
    std::unique_ptr<GreetingFormatter> formatter_;
};

// The only way the program ever builds a service.
// It plugs in a UserNameProvider and the factory's standard formatter
// with a default GreetingConfig{}.
GreetingService make_default_greeting_service();
// [/snippet:overbuilt]

}  // namespace overbuilt
