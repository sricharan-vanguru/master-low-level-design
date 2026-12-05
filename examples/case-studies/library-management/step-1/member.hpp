// A member of the library, and the fines they owe.
#pragma once

#include "types.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace library {

// [snippet:member]
// A library member and what they owe. A class, not a plain struct,
// because the balance has a rule: it can only go up by a real fine and
// down by a payment that does not take it below zero. The only way to
// change fines_ is through charge and pay, so the rule cannot be skipped.
class Member {
public:
    // The name is taken by value and moved in (std::move hands over the
    // text without copying it). A new member owes nothing.
    Member(MemberId id, std::string name) : id_(id), name_(std::move(name)) {}

    MemberId id() const { return id_; }
    const std::string& name() const { return name_; }
    Cents fines() const { return fines_; }

    // Adds a fine. A zero or negative "fine" is a bug in the caller, so it
    // throws std::invalid_argument rather than being quietly accepted.
    void charge(Cents fine) {
        if (fine <= 0) throw std::invalid_argument("a fine is positive");
        fines_ += fine;
    }
    // INV-5: what a member owes is never negative.
    // Accepts 1 cent up to the whole balance; anything else throws
    // std::invalid_argument and leaves fines_ unchanged. Library::pay checks
    // the same range first and returns Outcome::bad_amount instead.
    void pay(Cents amount) {
        if (amount <= 0 || amount > fines_) {
            throw std::invalid_argument("pay between 0.01 and what is owed");
        }
        fines_ -= amount;
    }

private:
    MemberId id_;
    std::string name_;
    Cents fines_ = 0;
};
// [/snippet:member]

}  // namespace library
