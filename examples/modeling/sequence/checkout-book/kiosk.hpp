// MOD-09 example: a self-service kiosk checks out one book. The page draws
// Kiosk::check_out as a sequence diagram; each call it makes on another
// object is one message in the diagram.
//
// Ownership: Kiosk owns none of its collaborators. It holds references to
// them, so all four must outlive it (main creates them first).
// Thread safety: none; use from one thread.
#pragma once

#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace lld::modeling::sequence {

// [snippet:collaborators]
// A library member as the kiosk needs them: an ID, a name for the receipt,
// and how many books they may have out at once. A plain value: the
// directory hands out copies of it.
struct Member {
    std::string id;
    std::string name;
    int loan_limit = 0;
};

// Knows: which library card belongs to which member.
class MemberDirectory {
public:
    // Registers a card. Adding a card that is already registered replaces
    // its member (insert_or_assign in kiosk.cpp).
    void add(std::string card, Member member);
    // Returns nothing if the card is not registered.
    // Otherwise returns a copy of the Member inside a std::optional, so the
    // caller never holds a pointer or reference into the directory.
    [[nodiscard]] std::optional<Member> find_by_card(const std::string& card) const;

private:
    std::map<std::string, Member> by_card_;  // card number -> member
};

// Knows: each copy's title, and whether it is on the shelf.
class Catalog {
public:
    // Adds a copy, on the shelf. A barcode already present is replaced.
    void add(std::string barcode, std::string title);
    // False for a barcode the catalog does not have.
    [[nodiscard]] bool is_on_shelf(const std::string& barcode) const;
    // Throw std::out_of_range for a barcode the catalog does not have.
    // title_of returns a reference to the title stored in the catalog, valid
    // until that copy is replaced or the catalog is destroyed.
    [[nodiscard]] const std::string& title_of(const std::string& barcode) const;
    void mark_lent(const std::string& barcode);

private:
    // Copy is private: only the catalog needs to know how a copy is stored.
    struct Copy {
        std::string title;
        bool on_shelf = true;
    };
    std::map<std::string, Copy> copies_;  // barcode -> copy
};

// One open loan: which copy, which member, and the day it is due back.
struct Loan {
    std::string barcode;
    std::string member_id;
    int due_day = 0;
};

// Knows: the open loans.
class LoanLedger {
public:
    // Records a loan. It does not check for duplicates: the kiosk only
    // opens a loan for a copy that is on the shelf.
    void open(Loan loan);
    // How many open loans this member has (it looks at every loan).
    [[nodiscard]] int count_for(const std::string& member_id) const;
    [[nodiscard]] const std::vector<Loan>& loans() const noexcept { return loans_; }

private:
    std::vector<Loan> loans_;
};

// What one receipt says: who borrowed what, and when it is due.
struct Receipt {
    std::string member_name;
    std::string title;
    int due_day = 0;
};

// Prints receipts while it has paper. Writes to a stream it does not own,
// which must outlive the printer.
class ReceiptPrinter {
public:
    // out is where receipts are written (std::cout in main, a string stream
    // in the tests); sheets is how many receipts it can print before the
    // paper runs out.
    ReceiptPrinter(std::ostream& out, int sheets) noexcept : out_(out), sheets_(sheets) {}
    // Returns false, printing nothing, if the printer is out of paper.
    // Otherwise writes one line, uses one sheet, and returns true.
    bool print(const Receipt& receipt);
    [[nodiscard]] int printed() const noexcept { return printed_; }

private:
    std::ostream& out_;  // a reference: the printer does not own the stream
    int sheets_;         // sheets left
    int printed_ = 0;    // receipts printed so far
};
// [/snippet:collaborators]

// [snippet:kiosk]
// Every way one checkout can end. lent_without_receipt is a success: the
// book is lent even though no receipt could be printed.
enum class Outcome { lent, lent_without_receipt, unknown_card, not_on_shelf, at_loan_limit };

// A short English description of an outcome, for printing. std::string_view
// is a read-only view of text; here it views a string literal, which lasts
// for the whole program, so the view never dangles.
[[nodiscard]] std::string_view describe(Outcome outcome) noexcept;

// Does: one checkout, by asking each collaborator in turn.
class Kiosk {
public:
    // Binds the kiosk to four collaborators that the caller owns, and sets
    // how long a loan lasts. The directory is const: the kiosk only reads it.
    Kiosk(const MemberDirectory& members, Catalog& catalog, LoanLedger& ledger,
          ReceiptPrinter& printer, int loan_days) noexcept
        : members_(members), catalog_(catalog), ledger_(ledger), printer_(printer),
          loan_days_(loan_days) {}

    // One checkout of the copy `barcode` for the member with library card
    // `card`, on day `today`. Refusals change nothing. See kiosk.cpp.
    Outcome check_out(const std::string& card, const std::string& barcode, int today);

private:
    const MemberDirectory& members_;
    Catalog& catalog_;
    LoanLedger& ledger_;
    ReceiptPrinter& printer_;
    int loan_days_;
};
// [/snippet:kiosk]

}  // namespace lld::modeling::sequence
