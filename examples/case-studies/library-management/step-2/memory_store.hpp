// The repositories kept in memory, for the tests and the demo. A real
// branch would put the city's database behind the same interfaces.
#pragma once

#include "repositories.hpp"

#include <map>
#include <optional>
#include <vector>

namespace library {

// [snippet:memory-store]
class InMemoryTitles final : public TitleRepository {
public:
    std::optional<Title> find(const Isbn& isbn) const override {
        const auto it = titles_.find(isbn);
        if (it == titles_.end()) return std::nullopt;
        return it->second;
    }
    void save(const Title& title) override { titles_.insert_or_assign(title.isbn, title); }

private:
    std::map<Isbn, Title> titles_;
};

class InMemoryCopies final : public CopyRepository {
public:
    std::optional<Copy> find(const Barcode& barcode) const override {
        const auto it = copies_.find(barcode);
        if (it == copies_.end()) return std::nullopt;
        return it->second;
    }
    void save(const Copy& copy) override { copies_.insert_or_assign(copy.barcode(), copy); }

    std::vector<Copy> copies_of(const Isbn& isbn) const override {
        return matching([&](const Copy& c) { return c.isbn() == isbn; });
    }
    std::vector<Copy> on_loan_to(MemberId member) const override {
        return matching([&](const Copy& c) {
            const auto* loan = std::get_if<OnLoan>(&c.status());
            return loan != nullptr && loan->member == member;
        });
    }
    std::vector<Copy> on_hold_shelf() const override {
        return matching([](const Copy& c) { return std::holds_alternative<OnHoldShelf>(c.status()); });
    }

private:
    // A scan of every copy: fine for the tests and the demo. A database
    // answers the same question with an index.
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
