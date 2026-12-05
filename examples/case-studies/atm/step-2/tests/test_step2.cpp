// Step 2: the step 1 tests, and the daily limit and deposits. Tests are
// named after the acceptance criteria on the CS-07 page.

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
// ATM and builds a new one on the same journal, bank, and devices, as a
// power cut and a reboot would.
struct World {
    ManualClock clock{start};
    FakeBank bank{key, clock};
    FakeDispenser dispenser;
    FakeAcceptor acceptor;
    Journal journal;
    AtmConfig config{"atm-7", dollars(20), dollars(400), 30s};
    std::unique_ptr<Atm> machine;

    explicit World(int notes = 50, Money balance = dollars(300), Money limit = dollars(500)) : dispenser(notes) {
        bank.open_account(card, "4321", balance, limit);
        restart();
    }
    void restart() {
        machine.reset();
        machine = std::make_unique<Atm>(config, bank, dispenser, acceptor, journal, clock);
    }
    Atm& atm() { return *machine; }

    // Inserts the card and enters the right PIN.
    void sign_in() {
        static_cast<void>(atm().insert_card(card));
        static_cast<void>(atm().enter_pin(toy::seal("4321", key)));
    }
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
LLD_TEST(ac_1_1_a_card_and_the_right_pin_open_a_session) {
    World w;
    LLD_CHECK_EQ(w.atm().insert_card(card).text, std::string("Enter your PIN."));
    LLD_CHECK(in<AwaitingPin>(w.atm()));
    const Response response = w.atm().enter_pin(toy::seal("4321", key));
    LLD_CHECK_EQ(response.card, CardAction::none);
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{1});
}

LLD_TEST(ac_1_2_wrong_pins_are_counted_by_the_bank_across_atms) {
    World w;
    Journal other_journal;
    FakeDispenser other_cassette(10);
    FakeAcceptor other_acceptor;
    AtmConfig other_config = w.config;
    other_config.machine_id = "atm-8";  // machine ids are unique: the bank keys holds by them
    Atm other(other_config, w.bank, other_cassette, other_acceptor, other_journal, w.clock);

    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("1111", key)).text, std::string("Wrong PIN. 2 tries left."));
    LLD_CHECK_EQ(w.atm().enter_pin(toy::seal("2222", key)).text, std::string("Wrong PIN. 1 try left."));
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

LLD_TEST(ac_1_4_a_bank_that_does_not_answer_returns_the_card) {
    World w;
    w.bank.fail_next(BankCall::verify);
    static_cast<void>(w.atm().insert_card(card));
    const Response response = w.atm().enter_pin(toy::seal("4321", key));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
}

LLD_TEST(ac_1_5_cancel_returns_the_card_and_ends_the_bank_session) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().cancel().card, CardAction::eject);
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
    static_cast<void>(w.atm().insert_card(card));
    LLD_CHECK_EQ(w.atm().cancel().card, CardAction::eject);  // before the PIN, too
}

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

LLD_TEST(ac_1_8_no_pin_and_no_whole_card_number_is_kept) {
    World w;
    const PinBlock pin = toy::seal("4321", key);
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
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00. You can take out 500.00 more today."));
    w.dispenser.fail_next(DispenseStatus::jammed);
    static_cast<void>(w.atm().withdraw(dollars(100)));
    w.restart();
    w.atm().resolve("atm-7-000001", false);  // so that the ATM is in service again
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00. You can take out 500.00 more today."));

    w.dispenser.fail_next(DispenseStatus::jammed);
    static_cast<void>(w.atm().withdraw(dollars(100)));  // this hold stays
    Journal other_journal;
    FakeDispenser other_cassette(10);
    FakeAcceptor other_acceptor;
    AtmConfig other_config = w.config;
    other_config.machine_id = "atm-8";  // machine ids are unique: the bank keys holds by them
    Atm other(other_config, w.bank, other_cassette, other_acceptor, other_journal, w.clock);
    static_cast<void>(other.insert_card(card));
    static_cast<void>(other.enter_pin(toy::seal("4321", key)));
    LLD_CHECK_EQ(other.check_balance().text, std::string("Available: 200.00. You can take out 400.00 more today."));
}

LLD_TEST(ac_2_2_a_balance_the_bank_does_not_answer_can_be_asked_again) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::available);
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("The bank is not answering. Try again."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 300.00. You can take out 500.00 more today."));
}

// [snippet:withdraw-tests]
LLD_TEST(ac_3_1_a_withdrawal_returns_the_card_gives_the_cash_and_commits) {
    World w;
    w.sign_in();
    const Response response = w.atm().withdraw(dollars(120));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK_EQ(response.cash, dollars(120));
    LLD_CHECK_EQ(w.dispenser.presented(), 6);
    LLD_CHECK_EQ(w.bank.balance(card), dollars(180));
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK(w.stages("atm-7-000001") ==
              (std::vector<Stage>{Stage::holding, Stage::dispensing, Stage::dispensed, Stage::committed}));
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
}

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

LLD_TEST(ac_3_3_not_enough_money_holds_nothing_and_keeps_the_session) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(320)).text,
                 std::string("Your account does not have enough money for that."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK(w.stages("atm-7-000001") == (std::vector<Stage>{Stage::holding, Stage::released}));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(300)).cash, dollars(300));
}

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

LLD_TEST(ac_3_5_a_release_the_bank_does_not_answer_is_settled_later) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::hold, true);
    w.bank.fail_next(BankCall::release);
    static_cast<void>(w.atm().withdraw(dollars(100)));
    LLD_CHECK_EQ(w.bank.held(card), dollars(100));
    LLD_CHECK_EQ(w.journal.open().size(), std::size_t{1});
    LLD_CHECK(in<Idle>(w.atm()));  // software can finish this one, so the ATM stays in service
    static_cast<void>(w.atm().tick());
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK(w.journal.open().empty());
}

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

LLD_TEST(ac_3_7_a_lost_commit_reply_charges_once) {
    World w;
    w.sign_in();
    w.bank.fail_next(BankCall::commit, true);
    LLD_CHECK_EQ(w.atm().withdraw(dollars(100)).cash, dollars(100));  // the customer has the cash
    LLD_CHECK_EQ(w.bank.balance(card), dollars(200));                 // and the bank did commit
    const std::vector<Entry> open = w.journal.open();
    LLD_CHECK_EQ(open.at(0).stage, Stage::dispensed);  // but the ATM does not know
    static_cast<void>(w.atm().tick());
    static_cast<void>(w.atm().settle());
    LLD_CHECK_EQ(w.bank.balance(card), dollars(200));  // committed again: still charged once
    LLD_CHECK(w.journal.open().empty());
}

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

LLD_TEST(ac_3_9_a_dispenser_that_throws_is_treated_as_a_jam) {
    class Broken final : public CashDispenser {
    public:
        [[nodiscard]] int notes_left() const noexcept override { return 10; }
        [[nodiscard]] DispenseStatus dispense(int) override { throw std::runtime_error("driver crashed"); }
    };
    World w;
    Broken broken;
    Atm machine(w.config, w.bank, broken, w.acceptor, w.journal, w.clock);
    static_cast<void>(machine.insert_card(card));
    static_cast<void>(machine.enter_pin(toy::seal("4321", key)));
    LLD_CHECK_EQ(machine.withdraw(dollars(40)).cash, Money{});
    LLD_CHECK(in<OutOfService>(machine));
    const std::vector<Entry> open = w.journal.open();
    LLD_CHECK_EQ(open.at(0).stage, Stage::jammed);
}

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
LLD_TEST(ac_4_1_after_a_crash_settle_finishes_what_software_can) {
    struct Case {
        Stage last;
        bool hold_reached_bank;
        Money balance_after;
    };
    for (const Case c : {Case{Stage::holding, true, dollars(300)}, Case{Stage::holding, false, dollars(300)},
                         Case{Stage::not_dispensed, true, dollars(300)}, Case{Stage::dispensed, true, dollars(200)}}) {
        World w;
        const PinReply signed_in = w.bank.verify(card, toy::seal("4321", key));
        if (c.hold_reached_bank) {
            LLD_CHECK_EQ(w.bank.hold(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::ok);
        }
        w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::holding, start});
        if (c.last != Stage::holding) w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::dispensing, start});
        if (c.last != Stage::holding) w.journal.append({"atm-7-000001", "****7899", dollars(100), c.last, start});
        w.restart();
        LLD_CHECK(in<Idle>(w.atm()));
        LLD_CHECK_EQ(w.atm().settle(), std::size_t{0});
        LLD_CHECK_EQ(w.bank.balance(card), c.balance_after);
        LLD_CHECK_EQ(w.bank.held(card), Money{});
        if (!c.hold_reached_bank) {
            // A hold that arrives after the release must not reserve money.
            LLD_CHECK_EQ(w.bank.hold(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::conflict);
            LLD_CHECK_EQ(w.bank.held(card), Money{});
        }
    }
}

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

LLD_TEST(ac_4_4_resolve_accepts_only_a_withdrawal_that_waits_for_an_operator) {
    World w;
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(20)));
    LLD_CHECK_THROWS(w.atm().resolve("atm-7-000001", true), std::invalid_argument);  // committed
    LLD_CHECK_THROWS(w.atm().resolve("atm-7-000999", true), std::invalid_argument);  // unknown
    LLD_CHECK_EQ(w.bank.balance(card), dollars(280));
}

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

LLD_TEST(ac_4_6_the_bank_makes_commit_and_release_safe_to_repeat) {
    ManualClock clock{start};
    FakeBank bank(key, clock);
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
        LLD_CHECK_THROWS(Atm(bad, w.bank, w.dispenser, w.acceptor, w.journal, w.clock), std::invalid_argument);
    }
}


// [snippet:limit-tests]
// The daily limit (FR-8). A reminder: LLD_TEST(name) defines one test,
// LLD_CHECK(condition) records a failure if the condition is false, and
// LLD_CHECK_EQ(actual, expected) records one, showing both values, if
// they differ. They come from the site's test header, lld_test.hpp.
// in<Ready>(machine) is a small helper in this file: true when the
// machine is in that state (std::holds_alternative on its variant).
//
// Step 2's World is step 1's with three changes: it also owns a
// FakeAcceptor, the World's `acceptor`, for deposits; its FakeBank reads
// the World's `clock` to know which day it is; and World(notes, balance,
// limit) takes the card's daily limit as a third argument, 500.00 if it
// is left out. These tests give the card 1000.00, so the balance is never
// what stops a withdrawal: only the limit is. A finished withdrawal ends
// the session, which is why a test signs in again before the next one.
//
// AC-6.1. 300.00 is taken out, leaving 200.00 of the day's 500.00. Then
// 220.00 would make 520.00, so the bank answers limit_exceeded: the
// journal shows that attempt (atm-7-000002, the second id) as holding
// then released, nothing is held, and the session stays in Ready. Then
// 200.00 brings the day to exactly 500.00, which is allowed: the bank
// refuses only a total above the limit.
LLD_TEST(ac_6_1_a_withdrawal_past_the_daily_limit_is_refused_and_the_session_stays) {
    World w(50, dollars(1000));
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(300)).cash, dollars(300));
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(220)).text, std::string("That is more than your daily limit allows."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK(w.stages("atm-7-000002") == (std::vector<Stage>{Stage::holding, Stage::released}));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(200)).cash, dollars(200));  // exactly the limit is allowed
    LLD_CHECK_EQ(w.bank.taken_today(card), dollars(500));
}

// AC-6.2. A second ATM, `other`, shares the World's bank and clock but
// has its own journal, cassette, and acceptor, like a machine down the
// road. 400.00 taken at atm-7 leaves 100.00 for the day, and the bank,
// which sees both machines, refuses 120.00 at atm-8 and allows 100.00.
LLD_TEST(ac_6_2_the_limit_counts_every_atm) {
    World w(50, dollars(1000));
    Journal other_journal;
    FakeDispenser other_cassette(50);
    FakeAcceptor other_acceptor;
    AtmConfig other_config = w.config;
    other_config.machine_id = "atm-8";  // ids are unique across machines: the bank keys holds by them
    Atm other(other_config, w.bank, other_cassette, other_acceptor, other_journal, w.clock);
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(400)));
    static_cast<void>(other.insert_card(card));
    static_cast<void>(other.enter_pin(toy::seal("4321", key)));
    LLD_CHECK_EQ(other.withdraw(dollars(120)).text, std::string("That is more than your daily limit allows."));
    LLD_CHECK_EQ(other.withdraw(dollars(100)).cash, dollars(100));
}

// AC-6.3. A hold counts toward the limit only while it may still become
// cash in someone's hand. First, a dispense that gives nothing (failed):
// the hold is released at once and never counts. Then a jam with no
// notes out (fail_next's notes_out is 0 when left out): the hold stays,
// and its 400.00 counts, because until someone counts the cassette the
// cash may be gone. The operator's resolve(..., false) says no cash left;
// the hold is released and the day is back to nothing taken, and the
// machine is back in service. A third 400.00 then goes through. Had
// either released hold still counted, 400.00 + 400.00 would pass 500.00.
LLD_TEST(ac_6_3_money_that_never_left_does_not_count) {
    World w(50, dollars(1000));
    w.sign_in();
    w.dispenser.fail_next(DispenseStatus::failed);
    static_cast<void>(w.atm().withdraw(dollars(400)));
    w.sign_in();
    w.dispenser.fail_next(DispenseStatus::jammed);
    static_cast<void>(w.atm().withdraw(dollars(400)));
    LLD_CHECK_EQ(w.bank.taken_today(card), dollars(400));  // a jam counts until it is counted
    w.atm().resolve("atm-7-000002", false);
    LLD_CHECK_EQ(w.bank.taken_today(card), Money{});
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(400)).cash, dollars(400));
}

// AC-6.4. The World's clock starts at 09:00 UTC on 2 March 2026, and the
// fake bank's day is the calendar day in UTC. 400.00 is taken at 09:00.
// At 23:59 the same day, 200.00 would pass 500.00 and is refused. One
// minute later it is midnight and a new day: the 400.00, made yesterday,
// no longer counts. The balance shows 600.00 (1000.00 less the 400.00)
// and the whole 500.00 for today, and 200.00 is allowed.
LLD_TEST(ac_6_4_the_limit_starts_again_each_day) {
    World w(50, dollars(1000));
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(400)));
    // advance takes std::chrono::seconds, so 14 hours 59 minutes is turned
    // into seconds first. 09:00 + 14:59 is 23:59.
    w.clock.advance(seconds{hours{14} + minutes{59}});  // 23:59 the same day
    w.sign_in();
    LLD_CHECK_EQ(w.atm().withdraw(dollars(200)).text, std::string("That is more than your daily limit allows."));
    static_cast<void>(w.atm().cancel());
    w.clock.advance(60s);  // midnight
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 600.00. You can take out 500.00 more today."));
    LLD_CHECK_EQ(w.atm().withdraw(dollars(200)).cash, dollars(200));
}

// AC-6.5. After 120.00 is taken, the balance screen shows both numbers
// the bank sends: 880.00 available (1000.00 less 120.00), and 380.00
// left of today's 500.00.
LLD_TEST(ac_6_5_the_balance_shows_what_is_left_today) {
    World w(50, dollars(1000));
    w.sign_in();
    static_cast<void>(w.atm().withdraw(dollars(120)));
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 880.00. You can take out 380.00 more today."));
}
// [/snippet:limit-tests]

// [snippet:deposit-tests]
// Deposits (FR-9). The acceptor's put(count) plays the customer pushing
// notes into the slot; deposit() takes them into escrow and shows the
// total, and confirm() stores and credits them. Notes are 20.00 each, and
// the World's default card has 300.00.
//
// AC-7.1. The whole path with nothing going wrong. Six notes go into
// escrow and the screen shows 120.00. deposit() writes nothing to the
// journal: until confirm, cancel can still give the notes back, so there
// is nothing to recover after a crash. confirm() then writes the four
// stages in order (expecting, storing, stored, committed); the six notes
// are in the store, the balance is 300.00 + 120.00 = 420.00, the card
// comes out, the machine is idle, and the bank session has been ended.
LLD_TEST(ac_7_1_a_deposit_is_stored_then_credited) {
    World w;
    w.sign_in();
    w.acceptor.put(6);
    LLD_CHECK_EQ(w.atm().deposit().text, std::string("You put in 120.00. Confirm or cancel."));
    LLD_CHECK(in<Depositing>(w.atm()));
    LLD_CHECK(w.journal.entries().empty());  // nothing is written until confirm
    const Response response = w.atm().confirm();
    LLD_CHECK_EQ(response.text, std::string("Deposited 120.00. Take your card."));
    LLD_CHECK_EQ(response.card, CardAction::eject);
    LLD_CHECK_EQ(w.acceptor.in_store(), 6);
    LLD_CHECK_EQ(w.bank.balance(card), dollars(420));
    LLD_CHECK(w.stages("atm-7-000001") ==
              (std::vector<Stage>{Stage::expecting, Stage::storing, Stage::stored, Stage::committed}));
    LLD_CHECK(in<Idle>(w.atm()));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
}

// AC-7.2. Two deposits that are never confirmed. The first, three notes,
// is cancelled, and the three come back. The second, two notes, is left
// for the 30-second timeout. tick() ends a session once 30 seconds or
// more have passed with no input, so at exactly 30 seconds it gives
// those two back too: five notes back in all. Nothing reached the store,
// the journal is still empty, the balance is still 300.00, and no bank
// session is left open.
LLD_TEST(ac_7_2_cancel_or_the_timeout_gives_the_notes_back) {
    World w;
    w.sign_in();
    w.acceptor.put(3);
    static_cast<void>(w.atm().deposit());
    LLD_CHECK_EQ(w.atm().cancel().text, std::string("Take your notes and your card."));
    LLD_CHECK_EQ(w.acceptor.given_back(), 3);
    w.sign_in();
    w.acceptor.put(2);
    static_cast<void>(w.atm().deposit());
    w.clock.advance(30s);
    LLD_CHECK_EQ(w.atm().tick().text, std::string("No input for a while. Take your notes and your card."));
    LLD_CHECK_EQ(w.acceptor.given_back(), 5);
    LLD_CHECK_EQ(w.acceptor.in_store(), 0);
    LLD_CHECK(w.journal.entries().empty());
    LLD_CHECK_EQ(w.bank.balance(card), dollars(300));
    LLD_CHECK_EQ(w.bank.open_sessions(), std::size_t{0});
}

// AC-7.3. deposit() with an empty slot accepts nothing, says so, and
// keeps the session in Ready, so confirm() has nothing to confirm and is
// "Not available now." With one note in escrow the machine is in
// Depositing, and every other event waits: a withdrawal, a balance, and a
// second deposit are all refused, and the state does not change.
LLD_TEST(ac_7_3_no_notes_keeps_the_session_and_other_events_wait) {
    World w;
    w.sign_in();
    LLD_CHECK_EQ(w.atm().deposit().text, std::string("No notes were accepted."));
    LLD_CHECK(in<Ready>(w.atm()));
    LLD_CHECK_EQ(w.atm().confirm().text, std::string("Not available now."));
    w.acceptor.put(1);
    static_cast<void>(w.atm().deposit());
    LLD_CHECK_EQ(w.atm().withdraw(dollars(20)).text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Not available now."));
    LLD_CHECK_EQ(w.atm().deposit().text, std::string("Not available now."));
    LLD_CHECK(in<Depositing>(w.atm()));
}

// AC-7.4. The bank does not answer the announcement, expect(). The loop
// runs the same test twice, once for each value in the brace list. With
// applied false, the request was lost on the way. With applied true, the
// bank recorded the expected deposit and only its reply was lost. The
// ATM cannot tell which, so both runs must end the same way: it releases
// the id (the bank answers ok whether or not it had heard of it) and
// gives the five notes back. Nothing is stored, the journal shows
// expecting then released, the bank expects nothing, and the balance is
// still 300.00.
LLD_TEST(ac_7_4_a_bank_that_does_not_answer_gives_the_notes_back) {
    for (const bool applied : {false, true}) {
        World w;
        w.sign_in();
        w.acceptor.put(5);
        static_cast<void>(w.atm().deposit());
        w.bank.fail_next(BankCall::expect, applied);
        LLD_CHECK_EQ(w.atm().confirm().text, std::string("The bank is not answering. Take your notes and your card."));
        LLD_CHECK_EQ(w.acceptor.given_back(), 5);
        LLD_CHECK_EQ(w.acceptor.in_store(), 0);
        LLD_CHECK(w.stages("atm-7-000001") == (std::vector<Stage>{Stage::expecting, Stage::released}));
        LLD_CHECK_EQ(w.bank.expected(card), Money{});
        LLD_CHECK_EQ(w.bank.balance(card), dollars(300));
    }
}

// AC-7.5. The store fails before any note moves (StoreStatus::failed),
// so the notes are still in escrow. The ATM gives all five back, writes
// not stored, and releases the expected deposit. Nothing is credited.
LLD_TEST(ac_7_5_notes_the_store_does_not_take_go_back) {
    World w;
    w.sign_in();
    w.acceptor.put(5);
    static_cast<void>(w.atm().deposit());
    w.acceptor.fail_next(StoreStatus::failed);
    LLD_CHECK_EQ(w.atm().confirm().text,
                 std::string("The machine could not take your notes. Take your notes and your card."));
    LLD_CHECK_EQ(w.acceptor.given_back(), 5);
    LLD_CHECK(w.stages("atm-7-000001") ==
              (std::vector<Stage>{Stage::expecting, Stage::storing, Stage::not_stored, Stage::released}));
    LLD_CHECK_EQ(w.bank.balance(card), dollars(300));
}

// AC-7.6. The credit (the commit after stored) gets no answer. The
// screen still says "Deposited", because the notes are in the store and
// the journal now records that the credit is owed. Straight after
// confirm, the balance is 400.00 if the bank applied the credit and
// 300.00 if not, and one entry is open, at stored. The restart shows that
// the journal alone is enough: the new machine's settle sends the commit
// again and returns 0, nothing left open. A repeated commit of an id the
// bank already committed is ok and adds nothing, and the second settle
// has nothing open to send. Either way the balance ends at 400.00: the
// 100.00 is credited exactly once.
LLD_TEST(ac_7_6_a_lost_credit_reply_is_retried_and_credits_once) {
    // applied: the bank credits it and the reply is lost. Not applied: the
    // request never arrives. The ATM cannot tell the two apart.
    for (const bool applied : {false, true}) {
        World w;
        w.sign_in();
        w.acceptor.put(5);
        static_cast<void>(w.atm().deposit());
        w.bank.fail_next(BankCall::commit, applied);
        LLD_CHECK_EQ(w.atm().confirm().text, std::string("Deposited 100.00. Take your card."));
        LLD_CHECK_EQ(w.bank.balance(card), applied ? dollars(400) : dollars(300));
        LLD_CHECK_EQ(w.journal.open().size(), std::size_t{1});
        w.restart();  // even after a restart, the journal says what is owed
        LLD_CHECK_EQ(w.atm().settle(), std::size_t{0});
        static_cast<void>(w.atm().settle());
        LLD_CHECK_EQ(w.bank.balance(card), dollars(400));
        LLD_CHECK_EQ(w.bank.expected(card), Money{});
    }
}

// AC-7.7. The store jams, run twice: with reached_store true, all five
// notes got into the store before it stopped; with false, none did. The
// ATM cannot see which, so both runs start the same way: it writes store
// jammed, the bank still expects the 100.00, and the machine is out of
// service. A restart reads the same entry from the journal and stays out
// of service. The operator then counts and passes the truth to resolve:
// if the notes reached the store, the deposit is committed and the
// balance is 400.00; if not, it is released and the balance stays 300.00.
// Either way the bank expects nothing more and the machine is idle.
LLD_TEST(ac_7_7_a_store_jam_waits_for_an_operator) {
    for (const bool reached_store : {true, false}) {
        World w;
        w.sign_in();
        w.acceptor.put(5);
        static_cast<void>(w.atm().deposit());
        w.acceptor.fail_next(StoreStatus::jammed, reached_store ? 5 : 0);
        static_cast<void>(w.atm().confirm());
        LLD_CHECK(in<OutOfService>(w.atm()));
        LLD_CHECK_EQ(w.bank.expected(card), dollars(100));
        w.restart();
        LLD_CHECK(in<OutOfService>(w.atm()));
        w.atm().resolve("atm-7-000001", reached_store);
        LLD_CHECK(in<Idle>(w.atm()));
        LLD_CHECK_EQ(w.bank.balance(card), reached_store ? dollars(400) : dollars(300));
        LLD_CHECK_EQ(w.bank.expected(card), Money{});
        LLD_CHECK(w.stages("atm-7-000001").back() == (reached_store ? Stage::committed : Stage::released));
    }
}

// AC-7.8. A journal left as a crash would leave it, one row per case.
// Case is a small struct written inside the test: the last stage written,
// whether the bank had heard of the deposit, the balance expected after
// settle, and whether only an operator can finish it. Each row:
//   expecting, heard       release, nothing credited             300.00
//   expecting, not heard   release of an unknown id (ok)         300.00
//   not stored             release                               300.00
//   stored                 commit: credited                      400.00
//   storing                out of service; settle leaves 1 open  300.00
// For each row the test plays the bank's side by hand (verify opens a
// session; expect announces the deposit if the bank heard), appends the
// journal entries up to the row's last stage, restarts, and settles. For
// the deposit the bank never heard of, it then sends the announcement
// late and checks that the bank refuses it.
LLD_TEST(ac_7_8_after_a_crash_settle_finishes_a_deposit_that_software_can) {
    struct Case {
        Stage last;
        bool bank_heard;
        Money balance_after;
        bool operator_needed;
    };
    for (const Case c : {Case{Stage::expecting, true, dollars(300), false},
                         Case{Stage::expecting, false, dollars(300), false},
                         Case{Stage::not_stored, true, dollars(300), false},
                         Case{Stage::stored, true, dollars(400), false},
                         Case{Stage::storing, true, dollars(300), true}}) {
        World w;
        // Straight to the bank, not through an ATM: this only opens a session.
        const PinReply signed_in = w.bank.verify(card, toy::seal("4321", key));
        if (c.bank_heard) {
            LLD_CHECK_EQ(w.bank.expect(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::ok);
        }
        // Each brace list is an Entry, in the order of its fields: id, masked
        // card, amount, stage, and time. Every row starts at expecting; all but
        // expecting add storing; and stored and not stored add their own stage.
        w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::expecting, start});
        if (c.last != Stage::expecting) w.journal.append({"atm-7-000001", "****7899", dollars(100), Stage::storing, start});
        if (c.last != Stage::expecting && c.last != Stage::storing) {
            w.journal.append({"atm-7-000001", "****7899", dollars(100), c.last, start});
        }
        w.restart();
        LLD_CHECK_EQ(in<OutOfService>(w.atm()), c.operator_needed);
        // settle returns how many entries are still open: 1 for the row only an
        // operator can finish, 0 for every other.
        LLD_CHECK_EQ(w.atm().settle(), std::size_t{c.operator_needed ? 1u : 0u});
        LLD_CHECK_EQ(w.bank.balance(card), c.balance_after);
        if (!c.bank_heard) {
            // An announcement that arrives after the release credits nothing.
            LLD_CHECK_EQ(w.bank.expect(signed_in.session, "atm-7-000001", dollars(100)), BankStatus::conflict);
            LLD_CHECK_EQ(w.bank.expected(card), Money{});
        }
    }
}

// AC-7.9. A driver that throws. Broken is a stand-in acceptor written
// inside the test: take_in always accepts 4 notes, store() throws, and
// give_back does nothing. The test builds its own Atm on the World's
// bank, dispenser, journal, and clock, with Broken as the acceptor;
// `broken` is declared before `machine`, so it lives longer than the Atm
// that points to it. confirm catches the exception and treats it as a
// jam, because after a throw nobody knows where the notes are: the one
// open entry is at store jammed, and the machine is out of service.
LLD_TEST(ac_7_9_an_acceptor_that_throws_is_treated_as_a_jam) {
    class Broken final : public NoteAcceptor {
    public:
        [[nodiscard]] int take_in() override { return 4; }
        [[nodiscard]] StoreStatus store() override { throw std::runtime_error("driver crashed"); }
        void give_back() override {}
    };
    World w;
    Broken broken;
    Atm machine(w.config, w.bank, w.dispenser, broken, w.journal, w.clock);
    static_cast<void>(machine.insert_card(card));
    static_cast<void>(machine.enter_pin(toy::seal("4321", key)));
    static_cast<void>(machine.deposit());
    static_cast<void>(machine.confirm());
    LLD_CHECK(in<OutOfService>(machine));
    const std::vector<Entry> open = w.journal.open();
    LLD_CHECK_EQ(open.at(0).stage, Stage::store_jammed);
}

// AC-7.10. Ten notes, 200.00, are deposited. None of it counts as taken
// today, and it does not raise the limit either: the balance shows
// 1200.00 available (1000.00 + 200.00) but still 500.00 to take out
// today, not 700.00.
LLD_TEST(ac_7_10_a_deposit_does_not_count_toward_the_limit_or_unlock_more) {
    World w(50, dollars(1000));
    w.sign_in();
    w.acceptor.put(10);
    static_cast<void>(w.atm().deposit());
    static_cast<void>(w.atm().confirm());
    LLD_CHECK_EQ(w.bank.taken_today(card), Money{});
    w.sign_in();
    LLD_CHECK_EQ(w.atm().check_balance().text, std::string("Available: 1200.00. You can take out 500.00 more today."));
}
// [/snippet:deposit-tests]

// [snippet:random-test]
// Random sessions, withdrawals, deposits, failures of every kind, new
// days, restarts, and an operator who counts truthfully. At the end, no
// money is lost or made: the account changed by exactly the cash that
// came out and the notes that reached the store.
//
// How it works. std::mt19937 is the standard library's Mersenne Twister
// random number generator. Seeded with the fixed number 2026, it gives
// the same numbers on every run, so a failure can be run again exactly.
// pick(12) turns its next number into a whole number from 0 to 11. Each
// of the 4,000 steps picks one of 12 actions; 10 and 11 both land on
// default, a settle. After every step two invariants are checked; after
// the loop, everything still open is finished and the money is counted.
// The card has 100,000.00 and a limit of 3,000.00 a day, and the
// cassette 5,000 notes: large, so that a long run does not simply run out
// of money or notes.
LLD_TEST(inv_money_moves_only_with_notes) {
    std::mt19937 random(2026);
    auto pick = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
    const Money limit = dollars(3000);
    World w(5000, dollars(100000), limit);
    // For each withdrawal or deposit the test made jam: true if its notes
    // really moved (all of them), false if none did. The operator in case 6
    // reads it, so the operator always counts truthfully.
    std::map<TxnId, bool> moved_by_jam;  // what the operator will find

    for (int step = 0; step < 4000; ++step) {
        switch (pick(12)) {
            case 0: static_cast<void>(w.atm().cancel()); break;
            // Case 1 signs in and then runs case 2's code too: [[fallthrough]] says
            // the missing break is on purpose. Case 2 on its own tries a withdrawal
            // in whatever state the machine is in, so it may be refused.
            case 1: w.sign_in(); [[fallthrough]];
            case 2: {
                // before: how many ids the journal had given out. If that grows, the
                // withdrawal passed the checks and was given an id.
                const auto before = w.journal.started();
                // 1 to 20 notes: 20.00 to 400.00. Then how it ends, set up in advance:
                // 0 the dispense fails, 1 it jams with nothing out, 2 it jams with every
                // note out, and 3 to 9 (seven times in ten) it works.
                const int notes = 1 + pick(20);
                const int how = pick(10);
                if (how == 0) w.dispenser.fail_next(DispenseStatus::failed);
                if (how == 1) w.dispenser.fail_next(DispenseStatus::jammed, 0);
                if (how == 2) w.dispenser.fail_next(DispenseStatus::jammed, notes);
                static_cast<void>(w.atm().withdraw(dollars(20 * notes)));
                // A new withdrawal started and a jam was set up: remember, under its id
                // (the last entry written is this withdrawal's), whether the cash left.
                // If the bank refused the hold, the dispenser was never used and this
                // is never read, because that entry never waits for an operator.
                if (w.journal.started() > before && (how == 1 || how == 2)) {
                    moved_by_jam[w.journal.entries().back().id] = how == 2;
                }
                // A failure set up above but not used (the withdrawal was refused before
                // dispensing) would otherwise hit a later withdrawal that has no entry in
                // moved_by_jam. Setting the next outcome back to dispensed, the normal
                // one, clears it.
                w.dispenser.fail_next(DispenseStatus::dispensed);  // a failure not used is cleared
                break;
            }
            // Case 3 sets up one bank failure: one of the six BankCall kinds, cast
            // from 0 to 5 (verify, available, hold, expect, commit, release), and
            // half the time applied, which means the bank does the work and only the
            // reply is lost. It waits until the next call of that kind.
            case 3: w.bank.fail_next(static_cast<BankCall>(pick(6)), pick(2) == 1); break;
            case 4:
                // Time passes: one time in 30 a whole day (a new day for the limit),
                // otherwise 0 to 39 seconds, which may pass the 30-second timeout. Both
                // sides of ?: are std::chrono::seconds, so the expression has one type.
                // Then tick settles and checks the timeout.
                w.clock.advance(pick(30) == 0 ? seconds{hours{24}} : seconds{pick(40)});
                static_cast<void>(w.atm().tick());
                break;
            case 5:
                // A power cut with notes in escrow is not modelled: see the page.
                // A restart is a power cut and a reboot on the same journal, bank, and
                // devices. It is skipped in Depositing because deposit() wrote nothing,
                // so the notes in escrow live only in the Depositing state, which the
                // restart destroys, and in the fake acceptor, which would keep them. The
                // design does not cover that case (Production limitations, on the page),
                // so the test does not check a made-up answer for it.
                if (!in<Depositing>(w.atm())) w.restart();
                break;
            // Case 6 is the operator: every open entry that only a person can finish
            // is resolved with the truth from moved_by_jam. journal.open() returns a
            // copy, so resolve can append to the journal while this loop reads it.
            // moved_by_jam.at throws if an id is missing, and the test runner counts
            // that as a failure: every operator stage must come from a jam set up here.
            case 6:
                for (const Entry& entry : w.journal.open()) {
                    if (needs_operator(entry.stage)) w.atm().resolve(entry.id, moved_by_jam.at(entry.id));
                }
                break;
            case 7: static_cast<void>(w.atm().check_balance()); break;
            // Case 8 is a deposit: sign in, put 0 to 7 notes in the slot, and take
            // them into escrow (with none, deposit says no notes were accepted). One
            // time in 3 it stops there and leaves the notes in escrow for a later
            // cancel, timeout, or confirm; otherwise it falls through to confirm.
            case 8:
                w.sign_in();
                w.acceptor.put(pick(8));
                static_cast<void>(w.atm().deposit());
                if (pick(3) == 0) break;  // and sometimes wait: cancel, a timeout, or a restart
                [[fallthrough]];
            // Case 9 confirms whatever is in escrow, with the same three ways to go
            // wrong as a withdrawal: 0 the store fails, 1 it jams with nothing in the
            // store, 2 it jams with every note in the store. The escrow count is read
            // first so that how == 2 knows how many notes to store.
            case 9: {
                const auto before = w.journal.started();
                const int escrow = w.acceptor.in_escrow();
                const int how = pick(10);
                if (how == 0) w.acceptor.fail_next(StoreStatus::failed);
                if (how == 1) w.acceptor.fail_next(StoreStatus::jammed, 0);
                if (how == 2) w.acceptor.fail_next(StoreStatus::jammed, escrow);
                static_cast<void>(w.atm().confirm());
                // As for a withdrawal: remember whether this deposit's notes reached the
                // store.
                if (w.journal.started() > before && (how == 1 || how == 2)) {
                    moved_by_jam[w.journal.entries().back().id] = how == 2;
                }
                // Clears a store failure that was not used, as for the dispenser above.
                w.acceptor.fail_next(StoreStatus::stored);
                break;
            }
            // 10 and 11: settle.
            default: static_cast<void>(w.atm().settle()); break;
        }
        // The bank never holds more than the open withdrawals, and never
        // lets a day pass the limit.
        // open adds up the amounts of the open withdrawals: those whose first
        // stage is holding (a deposit's is expecting). A new Money is 0.00. The
        // bank may hold less than that (a hold that never arrived, or a commit or
        // release applied but whose reply was lost), but never more: more would
        // mean money held for a withdrawal the journal has lost track of.
        Money open;
        for (const Entry& entry : w.journal.open()) {
            if (w.stages(entry.id).front() == Stage::holding) open = open + entry.amount;
        }
        LLD_CHECK(w.bank.held(card) <= open);
        LLD_CHECK(w.bank.taken_today(card) <= limit);
    }

    // At most one failure of each kind can be waiting, and a settle uses up
    // any commit or release failure it meets, so after a few settles none
    // is left to stop one. Then an operator finishes the rest.
    // The last settle, after the operator, sends again any commit or release
    // from resolve that met a waiting bank failure.
    for (int i = 0; i < 3; ++i) static_cast<void>(w.atm().settle());
    for (const Entry& entry : w.journal.open()) {
        if (needs_operator(entry.stage)) w.atm().resolve(entry.id, moved_by_jam.at(entry.id));
    }
    static_cast<void>(w.atm().settle());

    LLD_CHECK(w.journal.open().empty());
    LLD_CHECK_EQ(w.bank.held(card), Money{});
    LLD_CHECK_EQ(w.bank.expected(card), Money{});
    // Nothing is open, held, or expected. Each note is 20.00, that is 2000
    // cents, and std::int64_t{2000} makes the multiplication use the 64-bit
    // type that Money holds. So the balance must be the start, less 20.00 for
    // every note given out, plus 20.00 for every note that reached the store.
    const Money out{std::int64_t{2000} * w.dispenser.presented()};
    const Money in_store{std::int64_t{2000} * w.acceptor.in_store()};
    LLD_CHECK_EQ(w.bank.balance(card), dollars(100000) - out + in_store);
    // The run really moved many notes each way, so the balance check above
    // was not passed by a run that did almost nothing.
    LLD_CHECK(w.dispenser.presented() > 500);
    LLD_CHECK(w.acceptor.in_store() > 100);
}
// [/snippet:random-test]
