// Where titles, copies, and members are kept. The library's rules see
// only these interfaces; the city's database, a file, or the maps in
// memory_store.hpp can stand behind them.
#pragma once

#include "copy.hpp"
#include "member.hpp"
#include "title.hpp"
#include "types.hpp"

#include <optional>
#include <vector>

namespace library {

// [snippet:repositories]
// One repository per aggregate. Each find returns a copy of what is
// stored: the caller changes it and gives it back with save.
class TitleRepository {
public:
    virtual ~TitleRepository() = default;
    virtual std::optional<Title> find(const Isbn& isbn) const = 0;
    virtual void save(const Title& title) = 0;
};

class CopyRepository {
public:
    virtual ~CopyRepository() = default;
    virtual std::optional<Copy> find(const Barcode& barcode) const = 0;
    virtual void save(const Copy& copy) = 0;
    // The questions the rules ask, in the library's words.
    virtual std::vector<Copy> copies_of(const Isbn& isbn) const = 0;
    virtual std::vector<Copy> on_loan_to(MemberId member) const = 0;
    virtual std::vector<Copy> on_hold_shelf() const = 0;
};

class MemberRepository {
public:
    virtual ~MemberRepository() = default;
    virtual std::optional<Member> find(MemberId id) const = 0;
    virtual void save(const Member& member) = 0;
};
// [/snippet:repositories]

}  // namespace library
