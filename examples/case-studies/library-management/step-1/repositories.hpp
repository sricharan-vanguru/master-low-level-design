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
// Each class is an interface: `virtual ... = 0` declares a function with
// no body here ("pure virtual"), which every concrete repository must
// write. Library holds a TitleRepository& and so works with any of them.
// The virtual destructor makes it safe to destroy a concrete repository
// through a pointer to the interface.
class TitleRepository {
public:
    virtual ~TitleRepository() = default;
    // The title with this ISBN, or std::nullopt if there is none. The
    // result is a copy: changing it changes nothing stored until save.
    virtual std::optional<Title> find(const Isbn& isbn) const = 0;
    // Stores the title under its ISBN, adding it or replacing the old one.
    virtual void save(const Title& title) = 0;
};

// The same find and save, by barcode, plus three searches. Each search
// returns a std::vector of copies (possibly empty), not references into
// the store, so the caller may save while looping over the result.
class CopyRepository {
public:
    virtual ~CopyRepository() = default;
    virtual std::optional<Copy> find(const Barcode& barcode) const = 0;
    virtual void save(const Copy& copy) = 0;
    // The questions the rules ask, in the library's words.
    // Every copy of a title; the copies on loan to one member; and every
    // copy waiting on the hold shelf.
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
