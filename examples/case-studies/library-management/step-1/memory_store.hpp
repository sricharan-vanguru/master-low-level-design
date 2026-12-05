// The repositories kept in memory, for the tests and the demo. A real
// branch would put the city's database behind the same interfaces.
#pragma once

#include "repositories.hpp"

#include <map>
#include <optional>
#include <vector>

namespace library {

// [snippet:memory-store]
// Titles in a std::map, sorted by ISBN (which is why Isbn needs the `<`
// that its defaulted <=> provides). `final` means no class can derive from
// this one; `override` asks the compiler to check that each function
// really replaces one declared in TitleRepository.
class InMemoryTitles final : public TitleRepository {
public:
    // map::find returns an iterator: a position in the map, or end() if
    // the key is not there. it->second is the stored Title; returning it
    // copies it into the std::optional, so the caller gets its own copy.
    std::optional<Title> find(const Isbn& isbn) const override {
        const auto it = titles_.find(isbn);
        if (it == titles_.end()) return std::nullopt;
        return it->second;
    }
    // insert_or_assign adds the key if it is new and replaces the stored
    // value if it is not: "save" means both "add" and "update" here.
    void save(const Title& title) override { titles_.insert_or_assign(title.isbn, title); }

private:
    std::map<Isbn, Title> titles_;
};

// Copies in a std::map keyed by barcode, so the scans below visit them in
// barcode order (M1 before S1 before S2).
class InMemoryCopies final : public CopyRepository {
public:
    std::optional<Copy> find(const Barcode& barcode) const override {
        const auto it = copies_.find(barcode);
        if (it == copies_.end()) return std::nullopt;
        return it->second;
    }
    void save(const Copy& copy) override { copies_.insert_or_assign(copy.barcode(), copy); }

    // Each search hands `matching` a small test to apply to every copy.
    // The test is a lambda; [&] lets it read `isbn` (or `member`) from the
    // enclosing function by reference, which is safe because matching
    // finishes before the function returns.
    std::vector<Copy> copies_of(const Isbn& isbn) const override {
        return matching([&](const Copy& c) { return c.isbn() == isbn; });
    }
    // get_if gives a pointer to the OnLoan inside the status, or nullptr if
    // the copy is not on loan; only an OnLoan to this member matches.
    std::vector<Copy> on_loan_to(MemberId member) const override {
        return matching([&](const Copy& c) {
            const auto* loan = std::get_if<OnLoan>(&c.status());
            return loan != nullptr && loan->member == member;
        });
    }
    // [] captures nothing: this test needs only the copy it is given.
    std::vector<Copy> on_hold_shelf() const override {
        return matching([](const Copy& c) { return std::holds_alternative<OnHoldShelf>(c.status()); });
    }

private:
    // A scan of every copy: fine for the tests and the demo. A database
    // answers the same question with an index.
    // A template: Pred is whatever type of lambda the caller passes, and
    // pred(copy) calls it. `const auto& [barcode, copy]` unpacks each map
    // entry (a key and value pair) into two names without copying; only a
    // copy that matches is copied into the result.
    template <typename Pred>
    std::vector<Copy> matching(Pred pred) const {
        std::vector<Copy> found;
        for (const auto& [barcode, copy] : copies_) {
            if (pred(copy)) found.push_back(copy);
        }
        return found;
    }

    std::map<Barcode, Copy> copies_;
};

// Members in a std::map keyed by MemberId; the same find and save.
class InMemoryMembers final : public MemberRepository {
public:
    std::optional<Member> find(MemberId id) const override {
        const auto it = members_.find(id);
        if (it == members_.end()) return std::nullopt;
        return it->second;
    }
    void save(const Member& member) override { members_.insert_or_assign(member.id(), member); }

private:
    std::map<MemberId, Member> members_;
};
// [/snippet:memory-store]

}  // namespace library
