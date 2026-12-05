// MOD-03 example: an entity compared by identity, and a value compared by
// value.
//
// Ownership: Member owns its values. Thread safety: none.
#pragma once

#include "ids.hpp"

#include <string>
#include <utility>

namespace lld::identity {

// [snippet:address]
// A value object: two addresses with the same parts are the same address.
struct PostalAddress {
    std::string street;
    std::string town;
    std::string postcode;

    // `= default` asks the compiler to write ==: it compares street, then
    // town, then postcode, each with std::string's own ==, and is true only
    // if all three match. != comes free from ==.
    friend bool operator==(const PostalAddress&, const PostalAddress&) = default;
};
// [/snippet:address]

// [snippet:member]
// An entity: identified by its MemberId, which never changes. It
// deliberately has no operator==: "same member?" and "same details?" are
// different questions, so each has a function with a clear name.
class Member {
public:
    // The ID is set here, once, and no function changes it afterwards. The
    // name and address are kept, so they are taken by value and moved in.
    Member(MemberId id, std::string name, PostalAddress address)
        : id_(id), name_(std::move(name)), address_(std::move(address)) {}

    [[nodiscard]] MemberId id() const noexcept { return id_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] const PostalAddress& address() const noexcept { return address_; }

    // The details may change; the member stays the same member.
    void rename(std::string name) { name_ = std::move(name); }
    void move_to(PostalAddress address) { address_ = std::move(address); }

private:
    MemberId id_;
    std::string name_;
    PostalAddress address_;
};

// Identity: are these two objects about the same member? Only the IDs are
// compared; the details may differ, for example in an old copy. `inline`
// lets a function be defined in a header that several files include.
[[nodiscard]] inline bool same_member(const Member& a, const Member& b) noexcept {
    return a.id() == b.id();
}

// State: do they hold the same details? (Useful in tests and when checking
// whether an edit changed anything.) The ID is deliberately not compared:
// two different people can have the same name and address.
[[nodiscard]] inline bool same_details(const Member& a, const Member& b) {
    return a.name() == b.name() && a.address() == b.address();
}
// [/snippet:member]

}  // namespace lld::identity
