#include "overbuilt.hpp"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace overbuilt {

std::string UserNameProvider::name_of(const User& user) const {
    return user.name;
}

DefaultGreetingFormatter::DefaultGreetingFormatter(GreetingConfig config)
    : config_{std::move(config)} {}

// [snippet:overbuilt-format]
// The behaviour. A reader starting at main looks through four other
// functions before reaching it.
// Builds, for example, "Welcome, Kim! Your free trial lasts 14 days."
// piece by piece: += adds text to the end of `text`. Throws
// std::invalid_argument if trial_days is below 1.
std::string DefaultGreetingFormatter::format(const std::string& name, int trial_days) const {
    if (trial_days < 1) {
        throw std::invalid_argument{"a trial lasts at least 1 day"};
    }
    std::string text = config_.salutation;  // always "Welcome" in this program
    if (!name.empty()) {
        text += ", " + name;  // an empty name gives "Welcome!" with no comma
    }
    // std::to_string turns the number into digits; `?:` picks the singular
    // "day." for exactly 1 and the plural "days." otherwise.
    text += config_.punctuation + " Your free trial lasts " + std::to_string(trial_days) +
            (trial_days == 1 ? " day." : " days.");
    // Never runs here: nothing sets shout to true. It would turn every
    // letter into a capital. `char& letter` changes each character in
    // place. std::toupper needs an unsigned char value (a negative char
    // would be undefined behaviour), and its int result is cast back to char.
    if (config_.shout) {
        for (char& letter : text) {
            letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        }
    }
    return text;
}
// [/snippet:overbuilt-format]

std::unique_ptr<GreetingFormatter> GreetingFormatterFactory::create(FormatterKind kind,
                                                                    GreetingConfig config) {
    switch (kind) {
        case FormatterKind::standard:
            return std::make_unique<DefaultGreetingFormatter>(std::move(config));
    }
    throw std::invalid_argument{"unknown formatter kind"};
}

GreetingService::GreetingService(std::unique_ptr<NameProvider> names,
                                 std::unique_ptr<GreetingFormatter> formatter)
    : names_{std::move(names)}, formatter_{std::move(formatter)} {
    if (!names_ || !formatter_) {
        throw std::invalid_argument{"GreetingService needs a name provider and a formatter"};
    }
}

std::string GreetingService::greet(const User& user) const {
    return formatter_->format(names_->name_of(user), user.trial_days);
}

GreetingService make_default_greeting_service() {
    return GreetingService{
        std::make_unique<UserNameProvider>(),
        GreetingFormatterFactory::create(FormatterKind::standard, GreetingConfig{})};
}

}  // namespace overbuilt
