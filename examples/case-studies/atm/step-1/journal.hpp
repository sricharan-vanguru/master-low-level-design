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
// Where a withdrawal has got to. The ATM writes the next stage BEFORE
// each step whose effect it cannot see (a request to the bank, notes
// leaving the cassette), and the result after it. After a crash, the last
// stage of each withdrawal says what may have happened, and so what is
// still to do.
enum class Stage {
    holding,        // a hold was asked for; the bank may or may not have it
    dispensing,     // notes were being counted out; how many left is not known
    dispensed,      // the customer has the cash; the hold is still to commit
    not_dispensed,  // no cash left the machine; the hold is still to release
    jammed,         // stopped part way; an operator must count the cassette
    committed,      // final: the customer paid
    released,       // final: the customer paid nothing
};

// The name of a stage, for the demo's output and for error messages. A
// std::string_view of a string literal is safe to return: the literal
// lasts for the whole program. The switch names every stage and has no
// default, so a compiler warns if a new stage is added and not named
// here; the `return "?"` after it is never reached for a real Stage.
[[nodiscard]] constexpr std::string_view to_string(Stage stage) noexcept {
    switch (stage) {
        case Stage::holding: return "holding";
        case Stage::dispensing: return "dispensing";
        case Stage::dispensed: return "dispensed";
        case Stage::not_dispensed: return "not dispensed";
        case Stage::jammed: return "jammed";
        case Stage::committed: return "committed";
        case Stage::released: return "released";
    }
    return "?";
}

// Final stages end a withdrawal: nothing may be appended after them.
[[nodiscard]] constexpr bool is_final(Stage stage) noexcept {
    return stage == Stage::committed || stage == Stage::released;
}
// Stages that software cannot finish: someone must count the cash. A
// withdrawal left at one of these keeps the machine out of service.
[[nodiscard]] constexpr bool needs_operator(Stage stage) noexcept {
    return stage == Stage::dispensing || stage == Stage::jammed;
}

// One line of the journal: which withdrawal, for how much, the stage it
// reached, and when. A withdrawal is several entries with the same id,
// one per stage; the latest one is where it has got to.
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
// Entries are only ever added at the end, never changed or removed, so
// the full history of every withdrawal stays readable.
class Journal {
public:
    // Throws std::invalid_argument for an entry that does not follow the
    // last one of its withdrawal: a new id must start at holding, and
    // nothing follows a final stage.
    // Takes the entry by value, so it can be moved into the journal. If it
    // throws, the journal is left as it was.
    void append(Entry entry);

    // Every entry, oldest first. A const reference: callers can read the
    // journal's own vector but not change it, and no copy is made.
    [[nodiscard]] const std::vector<Entry>& entries() const noexcept { return entries_; }
    // The last entry of every withdrawal that is not final, in id order:
    // for one machine's zero-padded ids, the order they started.
    // Returns copies, in a new vector, so a caller may append to the
    // journal while looping over the result (as settle does).
    [[nodiscard]] std::vector<Entry> open() const;
    // How many withdrawals were ever started: the next sequence number
    // follows it, so an id is never used twice, even after a restart.
    [[nodiscard]] std::size_t started() const noexcept { return last_.size(); }

private:
    std::vector<Entry> entries_;
    // id -> position of its latest entry, so that append does not scan
    // entries_. A journal kept in a file rebuilds it when read at start-up.
    // It holds positions, not pointers: push_back may move the vector's
    // entries to new memory, which would leave a pointer dangling, but an
    // index still names the same entry.
    std::map<TxnId, std::size_t> last_;
};
// [/snippet:journal]

// "****1234": the journal and the screen never show a whole card number.
[[nodiscard]] std::string masked(const std::string& card);

}  // namespace atm
