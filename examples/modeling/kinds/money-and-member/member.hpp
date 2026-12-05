// MOD-02 example: Member, an entity.
//
// Ownership: a Member owns its values. Thread safety: none; one thread at
// a time.
#pragma once

#include "email_address.hpp"
#include "money.hpp"

#include <string>
#include <utility>

namespace lld::kinds {

// [snippet:member]
// An entity: a member is the same member for as long as they belong to the
// library, even if their name, e-mail address, and balance all change. The
// ID is that identity; it is set once and never changes.
//
// Invariant: balance() >= $0 (the library never owes a member money).
class Member {
public:
    // Takes each part by value and moves it in. The email is already an
    // EmailAddress, so it was checked by parse() before it got here. Every
    // member starts with a balance of $0.
    Member(std::string id, std::string name, EmailAddress email);

    [[nodiscard]] const std::string& id() const noexcept { return id_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] const EmailAddress& email() const noexcept { return email_; }
    [[nodiscard]] Money balance() const noexcept { return balance_; }

    // An entity changes: these replace one value with a new one. There is
    // deliberately no way to change id_.
    void rename(std::string name) { name_ = std::move(name); }
    void change_email(EmailAddress email) { email_ = std::move(email); }

    // Adds a fee to what the member owes.
    // Precondition: amount >= $0. Throws std::invalid_argument otherwise:
    // a negative charge would be a bug in the caller.
    void charge(Money amount);
    // Takes a payment off what the member owes.
    // Returns false, changing nothing, if amount is negative or more than
    // the balance: a member paying too much is an ordinary refusal, not a
    // bug, and refusing it keeps the balance from going below $0.
    bool pay(Money amount);

private:
    std::string id_;
    std::string name_;
    EmailAddress email_;
    Money balance_ = Money::cents(0);  // what the member owes; never below $0
};
// [/snippet:member]

}  // namespace lld::kinds
