// A member of the library, and the fines they owe.
#pragma once

#include "types.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace library {

// [snippet:member]
class Member {
public:
    Member(MemberId id, std::string name) : id_(id), name_(std::move(name)) {}

    MemberId id() const { return id_; }
    const std::string& name() const { return name_; }
    Cents fines() const { return fines_; }

    void charge(Cents fine) {
        if (fine <= 0) throw std::invalid_argument("a fine is positive");
        fines_ += fine;
    }
    // INV-5: what a member owes is never negative.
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
