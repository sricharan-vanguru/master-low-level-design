#pragma once

#include <cstddef>
#include <map>

#include <string>
#include <string_view>
#include <vector>

#include "bank.hpp"
#include "clock.hpp"
#include "money.hpp"

namespace atm {

// [snippet:journal]
// Where a withdrawal or a deposit has got to. The ATM writes the next
// stage BEFORE each step whose effect it cannot see (a request to the
// bank, notes moving inside the machine), and the result after it. After
// a crash, the last stage of each says what may have happened, and so
// what is still to do. A deposit is a withdrawal in reverse: the bank
// hears of it first, the notes move, and then the bank commits.
enum class Stage {
    holding,        // withdrawal: a hold was asked for; the bank may or may not have it
    dispensing,     // notes were being counted out; how many left is not known
    dispensed,      // the customer has the cash; the hold is still to commit
    not_dispensed,  // no cash left the machine; the hold is still to release
    jammed,         // stopped part way; an operator must count the cassette
    expecting,      // deposit: the bank was told; it may or may not have heard
    storing,        // notes were moving into the store; how many arrived is not known
    stored,         // the notes are in the store; the deposit is still to commit
    not_stored,     // the notes were given back; the deposit is still to release
    store_jammed,   // stopped part way; an operator must count the store
    committed,      // final: the money moved
    released,       // final: no money moved
};

[[nodiscard]] constexpr std::string_view to_string(Stage stage) noexcept {
    switch (stage) {
        case Stage::holding: return "holding";
        case Stage::dispensing: return "dispensing";
        case Stage::dispensed: return "dispensed";
        case Stage::not_dispensed: return "not dispensed";
        case Stage::jammed: return "jammed";
        case Stage::expecting: return "expecting";
        case Stage::storing: return "storing";
        case Stage::stored: return "stored";
        case Stage::not_stored: return "not stored";
        case Stage::store_jammed: return "store jammed";

        case Stage::committed: return "committed";
        case Stage::released: return "released";
    }
    return "?";
}

[[nodiscard]] constexpr bool is_final(Stage stage) noexcept {
    return stage == Stage::committed || stage == Stage::released;
}
// Stages that software cannot finish: someone must count the cash.
[[nodiscard]] constexpr bool needs_operator(Stage stage) noexcept {
    return stage == Stage::dispensing || stage == Stage::jammed || stage == Stage::storing ||
           stage == Stage::store_jammed;
}
// The first stage of a withdrawal or of a deposit.
[[nodiscard]] constexpr bool is_start(Stage stage) noexcept {
    return stage == Stage::holding || stage == Stage::expecting;
}

struct Entry {
    TxnId id;
    std::string card;  // masked: "****1234"
    Money amount{};
    Stage stage = Stage::holding;
    TimePoint at{};
};

// Append-only. Here it lives in memory, owned by main, so that a test can
// destroy an Atm and build a new one on the same journal, as a restart
// would. A real journal is a file that is flushed to disk on every append.
class Journal {
public:
    // Throws std::invalid_argument for an entry that does not follow the
    // last one of its id: a new id must start at holding or expecting,
    // and nothing follows a final stage.
    void append(Entry entry);

    [[nodiscard]] const std::vector<Entry>& entries() const noexcept { return entries_; }
    // The last entry of every id that is not final, in id order:
    // for one machine's zero-padded ids, the order they started.
    [[nodiscard]] std::vector<Entry> open() const;
    // How many withdrawals and deposits were ever started: the next sequence number
    // follows it, so an id is never used twice, even after a restart.
    [[nodiscard]] std::size_t started() const noexcept { return last_.size(); }

private:
    std::vector<Entry> entries_;
    // id -> position of its latest entry, so that append does not scan
    // entries_. A journal kept in a file rebuilds it when read at start-up.
    std::map<TxnId, std::size_t> last_;
};
// [/snippet:journal]

// "****1234": the journal and the screen never show a whole card number.
[[nodiscard]] std::string masked(const std::string& card);

}  // namespace atm
