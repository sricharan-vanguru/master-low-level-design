// MOD-02 example: EmailAddress, a validated value object.
//
// Ownership: owns its text. Thread safety: immutable after construction.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace lld::kinds {

// [snippet:email]
// A value object with a rule: the text has one '@', with something before
// and after it. The only way to get an EmailAddress is parse(), so every
// EmailAddress that exists follows the rule. (Real e-mail validation is
// far more involved; this rule is deliberately simple.)
class EmailAddress {
public:
    // Checks `text` against the rule. Returns an EmailAddress holding a copy
    // of the text if it passes, or an empty std::optional (std::nullopt) if
    // it does not. Bad input is an ordinary answer here, so nothing throws.
    // std::string_view lets a caller pass a string literal or std::string
    // without a copy; the copy is made only for a valid address.
    [[nodiscard]] static std::optional<EmailAddress> parse(std::string_view text);

    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    // Two addresses are equal when their text is equal: `= default` compares
    // text_. The comparison is exact, so "Ada@x" and "ada@x" differ.
    friend bool operator==(const EmailAddress&, const EmailAddress&) = default;

private:
    // Private: only parse() can create one, after checking the rule. The
    // string is taken by value and moved in, because the object keeps it.
    explicit EmailAddress(std::string text) : text_(std::move(text)) {}
    std::string text_;
};
// [/snippet:email]

}  // namespace lld::kinds
