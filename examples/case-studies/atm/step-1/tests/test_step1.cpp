// Step 1: sessions, PINs, balances, withdrawals, failures, and recovery
// after a restart. Tests are named after the acceptance criteria on the
// CS-07 page.

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "atm.hpp"
#include "fake_bank.hpp"
#include "lld_test.hpp"

using namespace atm;
using namespace std::chrono;

namespace atm {
std::ostream& operator<<(std::ostream& out, Money money) { return out << to_string(money); }
std::ostream& operator<<(std::ostream& out, Stage stage) { return out << to_string(stage); }
std::ostream& operator<<(std::ostream& out, CardAction card) { return out << static_cast<int>(card); }
std::ostream& operator<<(std::ostream& out, BankStatus status) { return out << static_cast<int>(status); }
}  // namespace atm

namespace {

constexpr unsigned key = 0x5a;
const std::string card = "4000001234567899";
const TimePoint start = sys_days{2026y / 3 / 2} + 9h;

// [snippet:world]
// Everything an ATM needs, declared before the ATM. restart destroys the
// ATM and builds a new one on the same journal, bank, and cassette, as a
// power cut and a reboot would.
// Its members are built in the order they are declared, top to bottom,
// and destroyed in the reverse order. So the clock, bank, cassette, and
// journal exist before the Atm that keeps pointers to them, and outlive
// it. The Atm is held in a std::unique_ptr, an owning pointer that deletes
// its object when it is reset or itself destroyed, so the world can throw
// one Atm away and build another.
struct World {
    ManualClock clock{start};
    FakeBank bank{key};
    // No count here: the constructor below gives it one, dispenser(notes).
    FakeDispenser dispenser;
    Journal journal;
    // Machine "atm-7", 20.00 notes, at most 400.00 at a time, a 30-second timeout.
    AtmConfig config{"atm-7", dollars(20), dollars(400), 30s};
    std::unique_ptr<Atm> machine;

    // By default a cassette of 50 notes (1,000.00) and an account with
    // 300.00 for `card`, PIN "4321". The account is opened before the
    // first Atm is built.
    explicit World(int notes = 50, Money balance = dollars(300)) : dispenser(notes) {
        bank.open_account(card, "4321", balance);
        restart();
    }
    // A power cut and a reboot. reset() destroys the old Atm first, so it
    // is gone before the new one starts; make_unique then builds a new Atm,
    // whose constructor reads the journal as a rebooted ATM would. The
    // bank, cassette, journal, and clock all survive.
    void restart() {
        machine.reset();
        machine = std::make_unique<Atm>(config, bank, dispenser, journal, clock);
    }
    // The current machine. Call it again after restart: a reference kept
    // from before would refer to the destroyed Atm.
    Atm& atm() { return *machine; }

    // Inserts the card and enters the right PIN.
    // static_cast<void>(...) says the Response is ignored on purpose.
    void sign_in() {
        static_cast<void>(atm().insert_card(card));
        static_cast<void>(atm().enter_pin(toy::seal("4321", key)));
    }
    // The stages one withdrawal went through, in the order they were
    // written: the journal's entries for that id only. Tests compare it with
    // a list such as holding, dispensing, dispensed, committed.
    [[nodiscard]] std::vector<Stage> stages(const TxnId& id) const {
        std::vector<Stage> result;
        for (const Entry& entry : journal.entries()) {
            if (entry.id == id) result.push_back(entry.stage);
        }
        return result;
    }
};
// [/snippet:world]

template <typename S>
bool in(const Atm& machine) {
    return std::holds_alternative<S>(machine.state());
}

}  // namespace

// [snippet:session-tests]
// LLD_TEST(name) defines one test function and registers it, so the test
// runner calls it. LLD_CHECK(condition) records a failure, with the file
// and line, if the condition is false, and the test carries on.
// LLD_CHECK_EQ(actual, expected) does the same for `actual == expected`,
// and also prints both values; the operator<< overloads at the top of this
// file let it print Money, Stage, CardAction, and BankStatus. They come
// from the site's small test header, lld_test.hpp.
//
// in<S>(machine), a helper defined above this excerpt, is true when the
// machine's state is currently an `S`, using std::holds_alternative:
// `in<Ready>(w.atm())` asks "is it Ready?".
//
// AC-1.1: a known card and the right PIN ("4321", sealed with the test
// key) move the machine from Idle to AwaitingPin to Ready, and open
// exactly one session at the bank.
LLD_TEST(ac_1_1_a_card_and_the_right_pin_open_a_session) {
    World w;
    LLD_CHECK_EQ(w.atm().insert_card(card).text, std::string("Enter your PIN."));
    LLD_CHECK(in<AwaitingPin>(w.atm()));
    const Response response = w.atm().enter_pin(toy::seal("4321", key));
    LLD_CHECK_EQ(response.card, CardAction::none);
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{1});
}

// AC-1.2: the bank, not the ATM, counts wrong PINs. Two wrong PINs at the
// world's ATM and a third at a second ATM (same bank and clock, its own
// journal and cassette) reach the bank's limit of three, so the second ATM
// keeps the card. After that the card is blocked, and the bank keeps it
// even with the right PIN.
LLD_TEST(ac_1_2_wrong_pins_are_counted_by_the_bank_across_atms) {
    World w;
    Journal other_journal;
    FakeDispenser other_cassette(10);
    AtmConfig other_config = w.config;
    other_config.machine_id = "atm-8";  // machine ids are unique: the bank keys holds by them
    Atm other(other_config, w.bank, other_cassette, other_journal, w.clock);

    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("1111", key)).text, std::string("Wrong PIN. 2 tries left."));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("2222", key)).text, std::string("Wrong PIN. 1 try left."));
    // Cancel ends this attempt; the bank still remembers the two wrong tries.
    static_cast<void>(w.atm().cancel());

    // The third wrong PIN, at another ATM, still keeps the card.
    static_cast<void>(other.insert_card(card));
    const Response kept = other.enter_pin(toy::seal("3333", key));
    LLD_CHECK_EQ(kept.card, CardAction::retain);
    LLD_CHECK(in<Idle>(other));

    // And now even the right PIN keeps it.
    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("4321", key)).card, CardAction::retain);
}

// AC-1.2, the other half: two wrong PINs and then the right one reset the
// bank's count to zero. So in a new session, one wrong PIN leaves 2 tries;
// without the reset it would have been the third, and the card kept.
LLD_TEST(ac_1_2_the_right_pin_resets_the_count) {
    World w;
    static_cast<void>(w.atm().insert_card(card));
    static_cast<void>(w.atm().enter_pin(toy::seal("1111", key)));
    static_cast<void>(w.atm().enter_pin(toy::seal("1111", key)));
    static_cast<void>(w.atm().enter_pin(toy::seal("4321", key)));
    static_cast<void>(w.atm().cancel());
    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("1111", key)).text, std::string("Wrong PIN. 2 tries left."));
}

// AC-1.3: a card the bank has blocked is kept (CardAction::retain) even
// with its right PIN; a card number the bank has never heard of is given
// back (eject). Either way the machine goes back to Idle.
LLD_TEST(ac_1_3_a_blocked_card_is_kept_and_an_unknown_one_returned) {
    World w;
    w.bank.open_account("5000000000000001", "1234", dollars(10));
    w.bank.block("5000000000000001");
    static_cast<void>(w.atm().insert_card("5000000000000001"));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("1234", key)).card, CardAction::retain);
    static_cast<void>(w.atm().insert_card("6000000000000002"));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("1234", key)).card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
}

// AC-1.4: fail_next(BankCall::verify) makes the bank's next verify answer
// unavailable without doing anything (applied defaults to false). The ATM
// cannot sign the customer in, so it gives the card back and goes to Idle.
LLD_TEST(ac_1_4_a_bank_that_does_not_answer_returns_the_card) {
    World w;
    w.bank.fail_next(BankCall::verify);
    static_cast<void>(w.atm().insert_card(card));
    const Response response = w.atm().enter_pin(toy::seal("4321", key));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
}

// AC-1.5: cancel gives the card back and ends the session at the bank, so
// open_sessions falls back to 0. Cancel also works while the machine is
// still waiting for the PIN.
LLD_TEST(ac_1_5_cancel_returns_the_card_and_ends_the_bank_session) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().cancel().card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().cancel().card, CardAction::eject);  // before the PIN, too
}

// AC-1.6: the 30-second timeout, checked to the second with the
// ManualClock. 29 seconds after signing in, tick does nothing (an empty
// text). Any input starts the count again. At exactly 30 seconds with no
// input, tick ends the session: `now - last_input < timeout` is false at
// 30. The same timeout applies while the machine waits for a PIN.
LLD_TEST(ac_1_6_a_session_with_no_input_ends_after_the_timeout) {
    World w;
    w.sign_in();
    w.clock.advance(29s);
    LLD_CHECK(w.atm().tick().text.empty());
    static_cast<void>(w.atm().check_balance());  // input: the 30 s start again
    w.clock.advance(29s);
    LLD_CHECK(w.atm().tick().text.empty());
    w.clock.advance(1s);
    LLD_CHECK_EQ(w.atm().tick().card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});

    static_cast<void>(w.atm().insert_card(card));  // waiting for a PIN times out too
    w.clock.advance(30s);
    LLD_CHECK_EQ(w.atm().tick().card, CardAction::eject);
}

// AC-1.7: an event the current state does not allow is answered "Not
// available now." and changes nothing. In Idle: withdraw, balance, PIN,
// and cancel. In Ready: a second card and a second PIN. The machine stays
// where it was, and nothing reaches the journal.
LLD_TEST(ac_1_7_an_event_in_the_wrong_state_changes_nothing) {
    World w;
    LLD_CHECK_EQ(w.atm().withdraw(dollars(20)).text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("4321", key)).text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().cancel().text, std::string("Not available now."));
    LLD_CHECK(in<Idle>(w.atm()));
    w.sign_in();
    LLD_CHECK_EQ(w.atm().insert_card(card).text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("4321", key)).text, std::string("Not available now."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK(w.journal.entries().empty());
}

// AC-1.8: the sealed PIN block does not contain the digits, and seal
// refuses a PIN of 3 digits, of 7 digits, or with a letter in it. After a
// withdrawal, every journal entry shows only "****7899", the card's last
// four digits. LLD_CHECK_THROWS(expression, type) runs the expression and
// records a failure unless it throws an exception of that type.
LLD_TEST(ac_1_8_no_pin_and_no_whole_card_number_is_kept) {
    World w;
    const PinBlock pin = toy::seal("4321", key);
    // find returns std::string::npos, meaning "not found", when the text is not there.
    LLD_CHECK(pin.sealed().find("4321") == std::string::npos);
    LLD_CHECK_THROWS(toy::seal("123", key), std::invalid_argument);
    LLD_CHECK_THROWS(toy::seal("1234567", key), std::invalid_argument);
    LLD_CHECK_THROWS(toy::seal("12a4", key), std::invalid_argument);
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(20)));
    for (const Entry& entry : w.journal.entries()) {
        LLD_CHECK_EQ(entry.card, std::string("****7899"));
    }
}
// [/snippet:session-tests]

LLD_TEST(ac_2_1_the_balance_is_the_money_available_less_holds) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00."));
    w.dispenser.fail_next(DispenseStatus::jammed);
    static_cast<void>(w.atm().withdraw(dollars(100)));
    w.restart();
    w.atm().resolve("atm-7-000001", false);  // so that the ATM is in service again
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00."));

    w.dispenser.fail_next(DispenseStatus::jammed);
    static_cast<void>(w.atm().withdraw(dollars(100)));  // this hold stays
    Journal other_journal;
    FakeDispenser other_cassette(10);
    AtmConfig other_config = w.config;
    other_config.machine_id = "atm-8";  // machine ids are unique: the bank keys holds by them
    Atm other(other_config, w.bank, other_cassette, other_journal, w.clock);
    static_cast<void>(other.insert_card(card));
    static_cast<void>(other.enter_pin(toy::seal("4321", key)));
    LLD_CHECK_EQ(other.check_balance().text, std::string("Available: 200.00."));
}

LLD_TEST(ac_2_2_a_balance_the_bank_does_not_answer_can_be_asked_again) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::available);
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("The bank is not answering. Try again."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00."));
}

// [snippet:withdraw-tests]
// AC-3.1: the path where nothing fails. 120.00 is six 20.00 notes. The
// card comes out and the cash is presented; the dispenser gave 6 notes;
// the bank took 120.00 (300.00 - 120.00 = 180.00) and holds nothing; the
// journal shows the four stages of a finished withdrawal; and the session
// is over.
LLD_TEST(ac_3_1_a_withdrawal_returns_the_card_gives_the_cash_and_commits) {
    World w;
    w.sign_in();
    const Response response = w.atm().withdraw(dollars(120));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK_EQ(response.cash, dollars(120));
    LLD_CHECK_EQ(w.dispenser.presented(), 6);
    LLD_CHECK_EQ(w.bank.balance(card), dollars(180));
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    // The extra brackets around the std::vector are needed: the preprocessor
    // would otherwise split the macro's argument at the commas in the braces.
    LLD_CHECK(w.stages("atm-7-000001") ==
              (std::vector<Stage>{Stage::holding, Stage::dispensing, Stage::dispensed, Stage::committed}));
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
}

// AC-3.2: amounts the machine cannot give are refused before the bank
// hears of them. World(5) loads only 5 notes, 100.00. 25.00 is not whole
// notes; zero and -20.00 are not positive; 420.00 is past this machine's
// 400.00 limit; 120.00 is six notes, one more than the cassette holds.
// The session stays open, and the journal is still empty: nothing is
// written for a refused amount.
LLD_TEST(ac_3_2_an_amount_the_machine_cannot_give_is_refused_before_the_bank) {
    World w(5);  // 100.00 in the cassette
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(Money{2500}).text, std::string("Choose a multiple of 20.00."));
    LLD_CHECK_EQ(w.atm().withdraw(Money{}).text, std::string("Choose a multiple of 20.00."));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(-20)).text, std::string("Choose a multiple of 20.00."));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(420)).text, std::string("This machine gives at most 400.00 at a time."));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(120)).text, std::string("This machine has only 100.00 left."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK(w.journal.entries().empty());
}

// AC-3.3: 320.00 is more than the 300.00 in the account. The bank answers
// insufficient_funds, so nothing is held; the journal records the attempt
// as holding, then released; the session stays Ready; and a smaller
// amount, 300.00, then goes through under a new id, atm-7-000002.
LLD_TEST(ac_3_3_not_enough_money_holds_nothing_and_keeps_the_session) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(320)).text,
                 std::string("Your account does not have enough money for that."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK(w.stages("atm-7-000001") == (std::vector<Stage>{Stage::holding, Stage::released}));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(300)).cash, dollars(300));
}

// AC-3.4: the hold gets no answer, in both ways a network can lose it.
// The loop runs the test twice: applied = false means the request was lost
// on the way there (the bank did nothing); true means the bank made the
// hold and only the reply was lost. Either way the ATM releases the id at
// once (release is ok even for an id the bank never saw), gives no cash,
// and ends the session with the card out. The journal: holding, released.
LLD_TEST(ac_3_4_a_hold_the_bank_does_not_answer_is_released) {
    for (const bool applied : {false, true}) {  // lost on the way there, or on the way back
        World w;
        w.sign_in();
        w.bank.fail_next(BankCall::hold, applied);
        const Response response = w.atm().withdraw(dollars(100));
        LLD_CHECK_EQ(response.cash, Money{});
        LLD_CHECK_EQ(response.card, CardAction::eject);
        LLD_CHECK_EQ(w.bank.held(card), Money{});
        LLD_CHECK_EQ(w.dispenser.presented(), 0);
        LLD_CHECK(w.stages("atm-7-000001") == (std::vector<Stage>{Stage::holding, Stage::released}));
    }
}

// AC-3.5: the hold arrives (only its reply is lost), and the release the
// ATM sends at once gets no answer either. So 100.00 is still held and the
// withdrawal stays open at holding. Software can finish that, so the
// machine stays in service. The next tick calls settle, which sends the
// release again; this time it works, and nothing is held or open.
LLD_TEST(ac_3_5_a_release_the_bank_does_not_answer_is_settled_later) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::hold, true);
    // A failure of another kind is kept apart: the fake keeps one waiting per kind.
    w.bank.fail_next(BankCall::release);
    static_cast<void>(w.atm().withdraw(dollars(100)));
    LLD_CHECK_EQ(w.bank.held(card), dollars(100));
    LLD_CHECK_EQ(w.journal.open().size(), std::size_t{1});
    LLD_CHECK(in<Idle>(w.atm()));  // software can finish this one, so the ATM stays in service
    static_cast<void>(w.atm().tick());
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK(w.journal.open().empty());
}

// AC-3.6: the dispenser fails before the first note (failed). No cash
// left, so the hold is released and the customer pays nothing: the balance
// stays 300.00, and the journal shows not dispensed, then released.
LLD_TEST(ac_3_6_a_dispenser_that_gives_nothing_releases_the_hold) {
    World w;
    w.sign_in();
    w.dispenser.fail_next(DispenseStatus::failed);
    const Response response = w.atm().withdraw(dollars(100));
    LLD_CHECK_EQ(response.cash, Money{});
    LLD_CHECK_EQ(w.bank.balance(card), dollars(300));
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK(w.stages("atm-7-000001") ==
              (std::vector<Stage>{Stage::holding, Stage::dispensing, Stage::not_dispensed, Stage::released}));
}

// AC-3.7: the commit is applied at the bank, but its reply is lost. The
// customer gets 100.00 and is charged (300.00 to 200.00), but the ATM saw
// "unavailable", so the entry stays open at dispensed. The next tick
// settles it: the commit is sent again, the bank answers ok without taking
// the money twice, and committed is written. The extra settle finds
// nothing to do. The balance stays 200.00: charged once.
LLD_TEST(ac_3_7_a_lost_commit_reply_charges_once) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::commit, true);
    LLD_CHECK_EQ(w.atm().withdraw(dollars(100)).cash, dollars(100));  // the customer has the cash
    LLD_CHECK_EQ(w.bank.balance(card), dollars(200));                 // and the bank did commit
    // open() returns a copy of the open entries. .at(0) checks the index
    // and would throw, not read past the end, if the copy were empty.
    const std::vector<Entry> open = w.journal.open();
    LLD_CHECK_EQ(open.at(0).stage, Stage::dispensed);  // but the ATM does not know
    static_cast<void>(w.atm().tick());
    static_cast<void>(w.atm().settle());
    LLD_CHECK_EQ(w.bank.balance(card), dollars(200));  // committed again: still charged once
    LLD_CHECK(w.journal.open().empty());
}

// AC-3.8: the dispenser jams with no notes out (fail_next's count defaults
// to 0, and the ATM cannot see it anyway). The customer gets the card and
// no cash; the 100.00 stays held and is not taken; the machine goes out of
// service and turns the next card away; and settle cannot finish the
// withdrawal, so it reports 1 still open and the hold stays.
LLD_TEST(ac_3_8_a_jam_keeps_the_hold_and_takes_the_atm_out_of_service) {
    World w;
    w.sign_in();
    w.dispenser.fail_next(DispenseStatus::jammed);
    const Response response = w.atm().withdraw(dollars(100));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK_EQ(response.cash, Money{});
    LLD_CHECK(in<OutOfService>(w.atm()));
    LLD_CHECK_EQ(w.bank.held(card), dollars(100));
    LLD_CHECK_EQ(w.bank.balance(card), dollars(300));
    LLD_CHECK_EQ(w.atm().insert_card(card).card, CardAction::eject);
    LLD_CHECK_EQ(w.atm().settle(), std::size_t{1});  // settle cannot finish it
    LLD_CHECK_EQ(w.bank.held(card), dollars(100));
}

// AC-3.9: a dispenser driver that throws. Broken is a dispenser made for
// this one test, as a class inside the function: it says it has 10 notes
// and throws from every dispense (its parameter has no name because it is
// not used). A second Atm is built on it, sharing the world's bank,
// journal, and clock. That Atm catches the exception and treats it as a
// jam: no cash, out of service, and the open entry is at jammed.
LLD_TEST(ac_3_9_a_dispenser_that_throws_is_treated_as_a_jam) {
    class Broken final : public CashDispenser {
    public:
        [[nodiscard]] int notes_left() const noexcept override { return 10; }
        [[nodiscard]] DispenseStatus dispense(int) override { throw std::runtime_error("driver crashed"); }
    };
    World w;
    Broken broken;
    Atm machine(w.config, w.bank, broken, w.journal, w.clock);
    static_cast<void>(machine.insert_card(card));
    static_cast<void>(machine.enter_pin(toy::seal("4321", key)));
    LLD_CHECK_EQ(machine.withdraw(dollars(40)).cash, Money{});
    LLD_CHECK(in<OutOfService>(machine));
    const std::vector<Entry> open = w.journal.open();
    LLD_CHECK_EQ(open.at(0).stage, Stage::jammed);
}

// AC-3.10: a cassette of 3 notes and a withdrawal of 60.00, all three. The
// withdrawal succeeds, and then the machine is out of service with the
// reason "no cash". std::get<OutOfService> reads the state as that type;
// it would throw std::bad_variant_access if the state were anything else,
// which the check on the line before rules out.
LLD_TEST(ac_3_10_the_last_notes_take_the_atm_out_of_service) {
    World w(3);
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(60)).cash, dollars(60));
    LLD_CHECK(in<OutOfService>(w.atm()));
    LLD_CHECK_EQ(std::get<OutOfService>(w.atm().state()).reason, std::string("no cash"));
}
// [/snippet:withdraw-tests]

// [snippet:recovery-tests]
// A crash can stop the ATM after any journal entry. Each case writes the
// journal and the bank as the crash left them, restarts, and settles.
//
// AC-4.1: four crash points that software can finish. Each Case names the
// last stage written, whether the hold reached the bank, and the balance
// expected after settle:
//   holding, hold at the bank         -> release it: still 300.00
//   holding, hold never arrived       -> release anyway, ok for an unseen id: 300.00
//   not dispensed, hold at the bank   -> release it: 300.00
//   dispensed, hold at the bank       -> commit it: 200.00
// The test plays the old machine by hand: it signs in at the bank directly
// (bank.verify), makes the hold, and appends the entries a crash would
// have left. Then restart builds a new Atm on that journal.
LLD_TEST(ac_4_1_after_a_crash_settle_finishes_what_software_can) {
    struct Case {
        Stage last;
        bool hold_reached_bank;
        Money balance_after;
    };
    // Each `c` is a copy of one Case from the brace list.
    for (const Case c : {Case{Stage::holding, true, dollars(300)}, Case{Stage::holding, false, dollars(300)},
                         Case{Stage::not_dispensed, true, dollars(300)}, Case{Stage::dispensed, true, dollars(200)}}) {
        World w;
        // The crashed machine's session; kept to send a late hold below.
        const PinReply signed_in = w.bank.verify(card, toy::seal("4321", key));
        if (c.hold_reached_bank) {
            LLD_CHECK_EQ(w.bank.hold(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::ok);
        }
        // An Entry is {id, masked card, amount, stage, time}. A withdrawal
        // that got past holding wrote dispensing before its last stage.
        w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::holding, start});
        if (c.last != Stage::holding) w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::dispensing, start});
        if (c.last != Stage::holding) w.journal.append({"atm-7-000001", "****7899", dollars(100), c.last, start});
        // None of these stages needs an operator, so the new machine starts
        // Idle, and settle finishes the withdrawal and reports 0 still open.
        w.restart();
        LLD_CHECK(in<Idle>(w.atm()));
        LLD_CHECK_EQ(w.atm().settle(), std::size_t{0});
        LLD_CHECK_EQ(w.bank.balance(card), c.balance_after);
        LLD_CHECK_EQ(w.bank.held(card), Money{});
        if (!c.hold_reached_bank) {
            // A hold that arrives after the release must not reserve money.
            // The release left a released record for the id at the bank, so
            // the late hold is a conflict.
            LLD_CHECK_EQ(w.bank.hold(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::conflict);
            LLD_CHECK_EQ(w.bank.held(card), Money{});
        }
    }
}

// AC-4.2: a crash after dispensing was written. Nobody knows how many
// notes left, so the restarted machine starts out of service, settle
// cannot finish it (1 still open), and the 100.00 stays held. An operator
// counts and calls resolve: cash_left true commits (balance 200.00), false
// releases (300.00). Either way nothing is held and the machine is Idle.
LLD_TEST(ac_4_2_a_crash_while_dispensing_waits_for_an_operator) {
    for (const bool cash_left : {true, false}) {
        World w;
        const PinReply signed_in = w.bank.verify(card, toy::seal("4321", key));
        LLD_CHECK_EQ(w.bank.hold(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::ok);
        w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::holding, start});
        w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::dispensing, start});
        w.restart();
        LLD_CHECK(in<OutOfService>(w.atm()));
        LLD_CHECK_EQ(w.atm().settle(), std::size_t{1});
        LLD_CHECK_EQ(w.bank.held(card), dollars(100));
        w.atm().resolve("atm-7-000001", cash_left);
        LLD_CHECK(in<Idle>(w.atm()));
        LLD_CHECK_EQ(w.bank.balance(card), cash_left ? dollars(200) : dollars(300));
        LLD_CHECK_EQ(w.bank.held(card), Money{});
    }
}

// AC-4.3: ids never repeat. One 20.00 withdrawal, a restart, and another.
// The new Atm numbers from journal.started(), so the second withdrawal is
// atm-7-000002, each id has its own four entries, and both were charged:
// 300.00 - 40.00 = 260.00. A counter kept in memory would have started
// again at atm-7-000001.
LLD_TEST(ac_4_3_ids_never_repeat_after_a_restart) {
    World w;
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(20)));
    w.restart();
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(20)));
    LLD_CHECK_EQ(w.stages("atm-7-000001").size(), std::size_t{4});
    LLD_CHECK_EQ(w.stages("atm-7-000002").size(), std::size_t{4});
    LLD_CHECK_EQ(w.bank.balance(card), dollars(260));
}

// AC-4.4: resolve is only for a withdrawal that waits for an operator. A
// finished (committed) withdrawal and an id that never existed both throw
// std::invalid_argument, and the balance stays at 280.00.
LLD_TEST(ac_4_4_resolve_accepts_only_a_withdrawal_that_waits_for_an_operator) {
    World w;
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(20)));
    LLD_CHECK_THROWS(w.atm().resolve("atm-7-000001", true), std::invalid_argument);  // committed
    LLD_CHECK_THROWS(w.atm().resolve("atm-7-000999", true), std::invalid_argument);  // unknown
    LLD_CHECK_EQ(w.bank.balance(card), dollars(280));
}

// AC-4.5: the Journal on its own checks the shape of each run. A new id
// that starts at dispensing throws; holding is accepted; a second holding
// for the same id throws; released is accepted (append checks the start
// and the end of a run, not each step between); and nothing may follow a
// final stage, so committed after released throws. One withdrawal was
// started, and none is open.
LLD_TEST(ac_4_5_the_journal_refuses_entries_out_of_order) {
    Journal journal;
    LLD_CHECK_THROWS(journal.append({"a-1", "****1", dollars(20), Stage::dispensing, start}), std::invalid_argument);
    journal.append({"a-1", "****1", dollars(20), Stage::holding, start});
    LLD_CHECK_THROWS(journal.append({"a-1", "****1", dollars(20), Stage::holding, start}), std::invalid_argument);
    journal.append({"a-1", "****1", dollars(20), Stage::released, start});
    LLD_CHECK_THROWS(journal.append({"a-1", "****1", dollars(20), Stage::committed, start}), std::invalid_argument);
    LLD_CHECK_EQ(journal.started(), std::size_t{1});
    LLD_CHECK(journal.open().empty());
}

// AC-4.6: the fake bank keeps the Bank contract, which every other test
// trusts. With id t-1: a repeated hold reserves 50.00 once; commit twice
// takes 50.00 once (300.00 to 250.00); release after commit is a conflict.
// With t-2: release twice is ok; commit after release is a conflict, and
// the balance is still 250.00. A commit of t-3, never held, is unknown.
LLD_TEST(ac_4_6_the_bank_makes_commit_and_release_safe_to_repeat) {
    FakeBank bank(key);
    bank.open_account(card, "4321", dollars(300));
    const PinReply signed_in = bank.verify(card, toy::seal("4321", key));
    LLD_CHECK_EQ(bank.hold(signed_in.session, "t-1", dollars(50)), BankStatus::ok);
    LLD_CHECK_EQ(bank.hold(signed_in.session, "t-1", dollars(50)), BankStatus::ok);  // a repeat
    LLD_CHECK_EQ(bank.held(card), dollars(50));
    LLD_CHECK_EQ(bank.commit("t-1"), BankStatus::ok);
    LLD_CHECK_EQ(bank.commit("t-1"), BankStatus::ok);
    LLD_CHECK_EQ(bank.balance(card), dollars(250));
    LLD_CHECK_EQ(bank.release("t-1"), BankStatus::conflict);
    LLD_CHECK_EQ(bank.hold(signed_in.session, "t-2", dollars(50)), BankStatus::ok);
    LLD_CHECK_EQ(bank.release("t-2"), BankStatus::ok);
    LLD_CHECK_EQ(bank.release("t-2"), BankStatus::ok);
    LLD_CHECK_EQ(bank.commit("t-2"), BankStatus::conflict);
    LLD_CHECK_EQ(bank.balance(card), dollars(250));
    LLD_CHECK_EQ(bank.commit("t-3"), BankStatus::unknown);
}
// [/snippet:recovery-tests]

LLD_TEST(ac_5_1_a_bad_config_is_rejected) {
    World w;
    for (const AtmConfig& bad : {AtmConfig{"", dollars(20), dollars(400), 30s},
                                AtmConfig{"atm-7", Money{}, dollars(400), 30s},
                                AtmConfig{"atm-7", dollars(20), dollars(10), 30s},
                                AtmConfig{"atm-7", dollars(20), dollars(400), 0s}}) {
        LLD_CHECK_THROWS(Atm(bad, w.bank, w.dispenser, w.journal, w.clock), std::invalid_argument);
    }
}

// [snippet:random-test]
// Random sessions, withdrawals, failures of every kind, restarts, and an
// operator who counts the cassette truthfully. At the end, no money is
// lost or made: the account fell by exactly the cash that came out.
LLD_TEST(inv_money_leaves_the_account_only_as_cash) {
    // A pseudo-random generator with a fixed seed, 2026: every run makes the
    // same 4,000 steps, so a failure can be repeated and debugged. pick(n)
    // is a small lambda that returns a number from 0 to n - 1; [&] lets it
    // use `random` by reference, so each call moves the generator on.
    std::mt19937 random(2026);
    auto pick = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    // A large cassette (5,000 notes) and balance, so many withdrawals can go through.
    World w(5000, dollars(100000));
    // For each withdrawal set up to jam: true if its notes left the machine.
    std::map<TxnId, bool> cash_out_by_jam;  // what the operator will find

    for (int step = 0; step < 4000; ++step) {
        // Nine kinds of step, picked at random: 0 cancel; 1 sign in, then
        // withdraw; 2 withdraw (refused unless a session is open); 3 make
        // the bank's next call of a random kind fail, applied or not; 4 let
        // 0 to 39 seconds pass, then tick; 5 restart; 6 the operator counts
        // every jam; 7 ask for the balance; 8 (default) settle.
        switch (pick(9)) {
            case 0: static_cast<void>(w.atm().cancel()); break;
            // [[fallthrough]] says that running on into case 2 is meant.
            case 1: w.sign_in(); [[fallthrough]];
            case 2: {
                // 1 to 20 notes (20.00 to 400.00). How it ends: 0 the dispenser
                // fails, 1 it jams with nothing out, 2 it jams with every note
                // out, 3 to 9 it works.
                const auto before = w.journal.started();
                const int notes = 1 + pick(20);
                const int how = pick(10);
                if (how == 0) w.dispenser.fail_next(DispenseStatus::failed);
                if (how == 1) w.dispenser.fail_next(DispenseStatus::jammed, 0);
                if (how == 2) w.dispenser.fail_next(DispenseStatus::jammed, notes);
                static_cast<void>(w.atm().withdraw(dollars(20 * notes)));
                // If a new withdrawal started (started() grew) and a jam was set
                // up, remember what the operator will find. The journal's last
                // entry belongs to this withdrawal. One that set up a jam but
                // never reached the dispenser leaves a map entry never used.
                if (w.journal.started() > before && (how == 1 || how == 2)) {
                    cash_out_by_jam[w.journal.entries().back().id] = how == 2;
                }
                // Setting the next ending to dispensed, the normal one, clears a
                // failure this withdrawal did not use (it was refused before the
                // dispenser), so a leftover jam cannot hit a later withdrawal
                // whose id is not in the map.
                w.dispenser.fail_next(DispenseStatus::dispensed);  // a failure not used is cleared
                break;
            }
            // static_cast<BankCall>(pick(5)) turns 0 to 4 into one of the five
            // kinds of call: verify, available, hold, commit, release.
            case 3: w.bank.fail_next(static_cast<BankCall>(pick(5)), pick(2) == 1); break;
            case 4: w.clock.advance(seconds{pick(40)}); static_cast<void>(w.atm().tick()); break;
            case 5: w.restart(); break;
            // journal.open() returns a copy, so resolve can append to the
            // journal while the loop walks the copy. In this test, only jams
            // wait for an operator (restarts happen between steps, never in
            // the middle of a dispense), and each jam is in the map; .at would
            // throw if one were not.
            case 6:
                for (const Entry& entry : w.journal.open()) {
                    if (needs_operator(entry.stage)) w.atm().resolve(entry.id, cash_out_by_jam.at(entry.id));
                }
                break;
            case 7: static_cast<void>(w.atm().check_balance()); break;
            default: static_cast<void>(w.atm().settle()); break;
        }
        // Holds on the bank are never more than the open withdrawals.
        // Every held amount must belong to a withdrawal the journal still
        // has open, or money would be stuck at the bank with nothing to
        // finish it. It may be less: an open holding whose hold never
        // arrived holds nothing, and an open dispensed one may already be
        // committed. `open` starts at zero.
        Money open;
        for (const Entry& entry : w.journal.open()) open = open + entry.amount;
        LLD_CHECK(w.bank.held(card) <= open);
    }

    // At most one failure of each kind can be waiting, and a settle uses up
    // any commit or release failure it meets, so after a few settles none
    // is left to stop one. Then an operator finishes the rest.
    for (int i = 0; i < 3; ++i) static_cast<void>(w.atm().settle());
    for (const Entry& entry : w.journal.open()) {
        if (needs_operator(entry.stage)) w.atm().resolve(entry.id, cash_out_by_jam.at(entry.id));
    }
    static_cast<void>(w.atm().settle());

    // Nothing is open, nothing is held, and the account fell by exactly
    // 20.00 (2,000 cents) for each note the dispenser presented. The count
    // is widened to std::int64_t before multiplying, to match Money's cents.
    LLD_CHECK(w.journal.open().empty());
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK_EQ(w.bank.balance(card), dollars(100000) - Money{std::int64_t{2000} * w.dispenser.presented()});
    LLD_CHECK(w.journal.started() > 50);  // the run did withdraw
}
// [/snippet:random-test]
