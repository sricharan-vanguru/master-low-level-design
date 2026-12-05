// Step 1 tests, named after the acceptance criteria on the CS-16 page:
//   ac_1_x  choosing a compartment     ac_4_x  courier operations and roles
//   ac_2_x  pickup codes               ac_5_x  the two state machines
//   ac_3_x  picking up                 ac_6_x  building a bank

#include <chrono>
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "lld_test.hpp"
#include "locker_bank.hpp"

using namespace locker;
using namespace std::chrono;

namespace locker {
std::ostream& operator<<(std::ostream& out, Size size) { return out << to_string(size); }
std::ostream& operator<<(std::ostream& out, CompartmentState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, ParcelState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, DepositRefusal refusal) { return out << to_string(refusal); }
std::ostream& operator<<(std::ostream& out, PickupRefusal refusal) { return out << to_string(refusal); }
std::ostream& operator<<(std::ostream& out, ParcelId id) { return out << "parcel " << id.value; }
}  // namespace locker

namespace {

const TimePoint start = sys_days{2026y / 3 / 2} + 9h;
constexpr seconds hold = 48h;

// "100001", "100002", ...: enough distinct codes for any test here.
std::vector<std::string> numbered_codes(std::size_t count) {
    std::vector<std::string> codes;
    for (std::size_t i = 1; i <= count; ++i) codes.push_back(std::to_string(100000 + i));
    return codes;
}

// [snippet:world]
// Everything a test needs. The members are built in the order written and
// destroyed in reverse, so the clock and codes outlive the bank that
// points at them.
struct World {
    ManualClock clock{start};
    ScriptedCodes codes;
    LockerBank bank;
    CourierAccess courier{bank};
    CustomerAccess customer{bank};

    explicit World(const std::vector<Size>& layout = {Size::small, Size::small, Size::medium, Size::large},
                   std::vector<std::string> code_list = numbered_codes(50))
        : codes(std::move(code_list)), bank(layout, hold, clock, codes) {}

    // Deposits and returns the receipt; the test fails if it was refused.
    Receipt put(Size size, const std::string& recipient = "alice") {
        DepositResult result = courier.deposit(ParcelInfo{recipient, size});
        LLD_CHECK(std::holds_alternative<Receipt>(result));
        if (auto* receipt = std::get_if<Receipt>(&result)) return *receipt;
        return Receipt{};
    }
};
// [/snippet:world]

DepositRefusal refusal_of(const DepositResult& result) {
    LLD_CHECK(std::holds_alternative<DepositRefusal>(result));
    const auto* refusal = std::get_if<DepositRefusal>(&result);
    return refusal != nullptr ? *refusal : DepositRefusal{};
}

PickupRefusal refusal_of(const PickupResult& result) {
    LLD_CHECK(std::holds_alternative<PickupRefusal>(result));
    const auto* refusal = std::get_if<PickupRefusal>(&result);
    return refusal != nullptr ? *refusal : PickupRefusal{};
}

// A snapshot of every compartment's state, to check "nothing changed".
std::vector<CompartmentState> states(const LockerBank& bank) {
    std::vector<CompartmentState> result;
    for (const Compartment& c : bank.compartments()) result.push_back(c.state());
    return result;
}

// [snippet:role-checks]
// Compile-time role checks: each `requires` asks "would this compile?".
// A private member does not, so the answer is false.
// A concept is a named yes-or-no question about a type T. can_collect<T>
// is true if, for some T object t, the line `t.collect_expired();` would
// compile. Nothing is called: the compiler only checks the expression.
template <typename T>
concept can_collect = requires(T& t) { t.collect_expired(); };
template <typename T>
concept can_deposit = requires(T& t, const ParcelInfo& info) { t.deposit(info); };
template <typename T>
concept can_pick_up = requires(T& t) { t.pick_up("123456"); };
// [/snippet:role-checks]

}  // namespace

// ---- ac_1: choosing a compartment ----

// [snippet:assignment-tests]
LLD_TEST(ac_1_1_a_parcel_goes_in_a_compartment_of_its_own_size) {
    World w({Size::large, Size::medium, Size::small});  // the small one is last
    LLD_CHECK_EQ(w.put(Size::small).compartment, CompartmentNumber{3});
    LLD_CHECK_EQ(w.put(Size::medium).compartment, CompartmentNumber{2});
    LLD_CHECK_EQ(w.put(Size::large).compartment, CompartmentNumber{1});
}

LLD_TEST(ac_1_2_the_lowest_numbered_free_compartment_of_that_size_wins) {
    World w({Size::small, Size::medium, Size::small, Size::small});
    LLD_CHECK_EQ(w.put(Size::small).compartment, CompartmentNumber{1});
    LLD_CHECK_EQ(w.put(Size::small).compartment, CompartmentNumber{3});
    LLD_CHECK_EQ(w.put(Size::small).compartment, CompartmentNumber{4});
}

LLD_TEST(ac_1_3_no_free_compartment_of_the_size_refuses_even_if_larger_ones_are_free) {
    World w;  // small, small, medium, large
    static_cast<void>(w.put(Size::small));
    static_cast<void>(w.put(Size::small));
    const auto before = states(w.bank);
    LLD_CHECK_EQ(refusal_of(w.courier.deposit({"bob", Size::small})), DepositRefusal::no_free_compartment);
    LLD_CHECK(states(w.bank) == before);
    LLD_CHECK_EQ(w.codes.used(), std::size_t{2});  // a refused deposit takes no code
    LLD_CHECK_EQ(w.bank.free_count(Size::large), std::size_t{1});
}

LLD_TEST(ac_1_4_a_full_bank_refuses_every_size) {
    World w;
    static_cast<void>(w.put(Size::small));
    static_cast<void>(w.put(Size::small));
    static_cast<void>(w.put(Size::medium));
    static_cast<void>(w.put(Size::large));
    for (const Size size : {Size::small, Size::medium, Size::large}) {
        LLD_CHECK_EQ(refusal_of(w.courier.deposit({"bob", size})), DepositRefusal::no_free_compartment);
    }
    LLD_CHECK_EQ(w.codes.used(), std::size_t{4});
}

LLD_TEST(ac_1_5_a_compartment_out_of_service_is_never_chosen) {
    World w;
    LLD_CHECK(w.courier.take_out_of_service(1));
    LLD_CHECK_EQ(w.put(Size::small).compartment, CompartmentNumber{2});
    LLD_CHECK_EQ(refusal_of(w.courier.deposit({"bob", Size::small})), DepositRefusal::no_free_compartment);
}

LLD_TEST(ac_1_6_a_compartment_emptied_by_pickup_is_chosen_again) {
    World w({Size::small});
    const Receipt first = w.put(Size::small);
    static_cast<void>(w.customer.pick_up(first.code));
    const Receipt second = w.put(Size::small, "bob");
    LLD_CHECK_EQ(second.compartment, CompartmentNumber{1});
    LLD_CHECK(!(second.parcel == first.parcel));
    LLD_CHECK(w.bank.compartment(1).parcel() == second.parcel);
}
// [/snippet:assignment-tests]

// ---- ac_2: pickup codes ----

LLD_TEST(ac_2_1_a_deposit_gets_the_next_code_and_expires_after_the_hold_time) {
    World w;
    w.clock.advance(90min);
    const Receipt receipt = w.put(Size::medium, "carol");
    LLD_CHECK_EQ(receipt.code, std::string("100001"));
    LLD_CHECK(receipt.expires_at == start + 90min + hold);
    const Parcel& parcel = w.bank.parcel(receipt.parcel);
    LLD_CHECK_EQ(parcel.code(), receipt.code);
    LLD_CHECK_EQ(parcel.info().recipient, std::string("carol"));
    LLD_CHECK_EQ(parcel.info().size, Size::medium);
    LLD_CHECK_EQ(parcel.compartment(), receipt.compartment);
    LLD_CHECK(parcel.deposited_at() == start + 90min);
    LLD_CHECK_EQ(parcel.state(), ParcelState::deposited);
    LLD_CHECK_EQ(w.bank.compartment(receipt.compartment).state(), CompartmentState::occupied);
}

LLD_TEST(ac_2_2_a_code_any_parcel_has_had_is_skipped_and_a_new_one_drawn) {
    // Two used codes in a row, then a new one: the third and last attempt succeeds.
    World w({Size::small, Size::small}, {"111111", "111111", "111111", "222222"});
    const Receipt first = w.put(Size::small);
    static_cast<void>(w.customer.pick_up(first.code));  // used codes still count
    const Receipt second = w.put(Size::small);
    LLD_CHECK_EQ(second.code, std::string("222222"));
    LLD_CHECK_EQ(w.codes.used(), std::size_t{4});
}

LLD_TEST(ac_2_3_after_three_used_codes_in_a_row_the_deposit_is_refused_unchanged) {
    World w({Size::small, Size::small}, {"111111", "111111", "111111", "111111", "333333"});
    static_cast<void>(w.put(Size::small));
    const auto before = states(w.bank);
    LLD_CHECK_EQ(refusal_of(w.courier.deposit({"bob", Size::small})), DepositRefusal::no_unique_code);
    LLD_CHECK(states(w.bank) == before);
    LLD_CHECK_EQ(w.codes.used(), std::size_t{4});  // one, then three attempts
    LLD_CHECK_THROWS(w.bank.parcel(ParcelId{2}), std::out_of_range);  // no record was added
    // The next deposit draws again, and its first draw is the new code.
    LLD_CHECK_EQ(w.put(Size::small).code, std::string("333333"));
}

LLD_TEST(ac_2_4_a_code_source_that_throws_leaves_the_bank_unchanged) {
    World w({Size::small, Size::small}, {"111111"});
    static_cast<void>(w.put(Size::small));
    const auto before = states(w.bank);
    LLD_CHECK_THROWS(w.courier.deposit({"bob", Size::small}), std::out_of_range);
    LLD_CHECK(states(w.bank) == before);
    LLD_CHECK_THROWS(w.bank.parcel(ParcelId{2}), std::out_of_range);
}

// ---- ac_3: picking up ----

// [snippet:pickup-tests]
LLD_TEST(ac_3_1_the_right_code_opens_the_compartment_and_frees_it) {
    World w;
    const Receipt receipt = w.put(Size::small);
    const PickupResult result = w.customer.pick_up(receipt.code);
    const auto* opened = std::get_if<Opened>(&result);
    LLD_CHECK(opened != nullptr);
    if (opened != nullptr) {
        LLD_CHECK_EQ(opened->compartment, receipt.compartment);
        LLD_CHECK_EQ(opened->parcel, receipt.parcel);
    }
    LLD_CHECK_EQ(w.bank.parcel(receipt.parcel).state(), ParcelState::picked_up);
    LLD_CHECK_EQ(w.bank.compartment(receipt.compartment).state(), CompartmentState::free);
    LLD_CHECK(!w.bank.compartment(receipt.compartment).parcel().has_value());
}

LLD_TEST(ac_3_2_a_wrong_code_is_refused_and_changes_nothing) {
    World w;
    const Receipt receipt = w.put(Size::small);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up("999999")), PickupRefusal::unknown_code);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up("")), PickupRefusal::unknown_code);
    LLD_CHECK_EQ(w.bank.parcel(receipt.parcel).state(), ParcelState::deposited);
    LLD_CHECK_EQ(w.bank.compartment(receipt.compartment).state(), CompartmentState::occupied);
}

LLD_TEST(ac_3_3_a_code_works_once) {
    World w;
    const Receipt receipt = w.put(Size::small);
    LLD_CHECK(std::holds_alternative<Opened>(w.customer.pick_up(receipt.code)));
    const Receipt next = w.put(Size::small, "bob");  // takes compartment 1 again
    LLD_CHECK_EQ(next.compartment, receipt.compartment);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up(receipt.code)), PickupRefusal::code_already_used);
    LLD_CHECK_EQ(w.bank.parcel(next.parcel).state(), ParcelState::deposited);  // bob's is safe
}

LLD_TEST(ac_3_4_a_code_works_until_one_second_before_expiry) {
    World w;
    const Receipt receipt = w.put(Size::small);
    w.clock.advance(hold - 1s);
    LLD_CHECK(std::holds_alternative<Opened>(w.customer.pick_up(receipt.code)));
}

LLD_TEST(ac_3_5_at_exactly_the_expiry_time_the_code_is_refused_and_the_parcel_expires) {
    World w;
    const Receipt receipt = w.put(Size::small);
    w.clock.advance(hold);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up(receipt.code)), PickupRefusal::code_expired);
    LLD_CHECK_EQ(w.bank.parcel(receipt.parcel).state(), ParcelState::expired);
    // The parcel is still inside, waiting for a courier.
    LLD_CHECK_EQ(w.bank.compartment(receipt.compartment).state(), CompartmentState::occupied);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up(receipt.code)), PickupRefusal::code_expired);
}

LLD_TEST(ac_3_6_the_screen_shows_one_message_for_every_refusal) {
    const std::string_view text = customer_message(PickupRefusal::unknown_code);
    LLD_CHECK(customer_message(PickupRefusal::code_already_used) == text);
    LLD_CHECK(customer_message(PickupRefusal::code_expired) == text);
    LLD_CHECK(to_string(PickupRefusal::unknown_code) != to_string(PickupRefusal::code_expired));
}
// [/snippet:pickup-tests]

// ---- ac_4: courier operations and roles ----

// [snippet:role-test]
LLD_TEST(ac_4_1_only_a_courier_deposits_and_collects_only_a_customer_picks_up) {
    LLD_CHECK(can_deposit<CourierAccess> && can_collect<CourierAccess>);
    LLD_CHECK(!can_pick_up<CourierAccess>);
    LLD_CHECK(can_pick_up<CustomerAccess>);
    LLD_CHECK(!can_collect<CustomerAccess> && !can_deposit<CustomerAccess>);
    LLD_CHECK(!can_collect<LockerBank> && !can_deposit<LockerBank> && !can_pick_up<LockerBank>);
}
// [/snippet:role-test]

// [snippet:courier-tests]
LLD_TEST(ac_4_2_a_courier_collects_only_parcels_whose_time_is_up) {
    World w;
    const Receipt early = w.put(Size::small, "alice");
    w.clock.advance(1h);
    const Receipt late = w.put(Size::large, "bob");
    const Receipt taken = w.put(Size::medium, "carol");
    static_cast<void>(w.customer.pick_up(taken.code));
    w.clock.advance(hold - 1h);  // alice's time is up exactly now; bob's in an hour

    const std::vector<Opened> opened = w.courier.collect_expired();
    LLD_CHECK_EQ(opened.size(), std::size_t{1});
    if (!opened.empty()) {
        LLD_CHECK_EQ(opened[0].parcel, early.parcel);
        LLD_CHECK_EQ(opened[0].compartment, early.compartment);
    }
    LLD_CHECK_EQ(w.bank.parcel(early.parcel).state(), ParcelState::returned);
    LLD_CHECK_EQ(w.bank.compartment(early.compartment).state(), CompartmentState::free);
    LLD_CHECK_EQ(w.bank.parcel(late.parcel).state(), ParcelState::deposited);
    LLD_CHECK_EQ(w.bank.parcel(taken.parcel).state(), ParcelState::picked_up);
}

LLD_TEST(ac_4_3_collected_parcels_are_not_collected_twice_and_their_codes_stay_expired) {
    World w;
    const Receipt a = w.put(Size::small, "alice");
    const Receipt b = w.put(Size::large, "bob");
    w.clock.advance(hold);
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up(a.code)), PickupRefusal::code_expired);  // a expires here
    const std::vector<Opened> opened = w.courier.collect_expired();  // b expires here
    LLD_CHECK_EQ(opened.size(), std::size_t{2});
    if (opened.size() == 2) {  // in compartment order
        LLD_CHECK_EQ(opened[0].parcel, a.parcel);
        LLD_CHECK_EQ(opened[1].parcel, b.parcel);
    }
    LLD_CHECK(w.courier.collect_expired().empty());
    LLD_CHECK_EQ(refusal_of(w.customer.pick_up(b.code)), PickupRefusal::code_expired);
    LLD_CHECK_EQ(w.bank.parcel(b.parcel).state(), ParcelState::returned);
}

LLD_TEST(ac_4_4_expiring_marks_parcels_but_leaves_them_in_place) {
    World w;
    const Receipt a = w.put(Size::small);
    w.clock.advance(hold - 1s);
    LLD_CHECK(w.bank.expire_overdue().empty());
    w.clock.advance(1s);
    const std::vector<ParcelId> due = w.bank.expire_overdue();
    LLD_CHECK_EQ(due.size(), std::size_t{1});
    LLD_CHECK_EQ(w.bank.parcel(a.parcel).state(), ParcelState::expired);
    LLD_CHECK_EQ(w.bank.compartment(a.compartment).state(), CompartmentState::occupied);
    LLD_CHECK(w.bank.expire_overdue().empty());  // already expired: not listed again
}
// [/snippet:courier-tests]

LLD_TEST(ac_4_5_only_a_free_compartment_goes_out_of_service_and_only_a_closed_one_returns) {
    World w;
    const Receipt a = w.put(Size::small);
    LLD_CHECK(!w.courier.take_out_of_service(a.compartment));  // occupied
    LLD_CHECK(!w.courier.return_to_service(2));                // free, not closed
    LLD_CHECK(w.courier.take_out_of_service(2));
    LLD_CHECK_EQ(w.bank.compartment(2).state(), CompartmentState::out_of_service);
    LLD_CHECK(!w.courier.take_out_of_service(2));  // already closed
    LLD_CHECK_EQ(w.bank.free_count(Size::small), std::size_t{0});
    LLD_CHECK(w.courier.return_to_service(2));
    LLD_CHECK_EQ(w.bank.compartment(2).state(), CompartmentState::free);
    LLD_CHECK_EQ(w.bank.compartment(a.compartment).state(), CompartmentState::occupied);
    LLD_CHECK_THROWS(w.courier.take_out_of_service(0), std::out_of_range);
    LLD_CHECK_THROWS(w.courier.return_to_service(5), std::out_of_range);
}

// ---- ac_5: the state machines ----

LLD_TEST(ac_5_1_the_compartment_moves_are_exactly_the_table) {
    using S = CompartmentState;
    const S all[] = {S::free, S::occupied, S::out_of_service};
    for (const S from : all) {
        for (const S to : all) {
            const bool expected = (from == S::free && to == S::occupied) ||
                                  (from == S::free && to == S::out_of_service) ||
                                  (from == S::occupied && to == S::free) ||
                                  (from == S::out_of_service && to == S::free);
            LLD_CHECK_EQ(can_move(from, to), expected);
        }
    }
}

LLD_TEST(ac_5_2_the_parcel_moves_are_exactly_the_table) {
    using S = ParcelState;
    const S all[] = {S::deposited, S::picked_up, S::expired, S::returned};
    for (const S from : all) {
        for (const S to : all) {
            const bool expected = (from == S::deposited && to == S::picked_up) ||
                                  (from == S::deposited && to == S::expired) ||
                                  (from == S::expired && to == S::returned);
            LLD_CHECK_EQ(can_move(from, to), expected);
        }
    }
}

LLD_TEST(ac_5_3_an_illegal_move_throws_and_changes_nothing) {
    Compartment c(1, Size::small);
    LLD_CHECK_THROWS(c.release(), std::logic_error);
    LLD_CHECK_THROWS(c.return_to_service(), std::logic_error);
    c.occupy(ParcelId{7});
    LLD_CHECK_THROWS(c.occupy(ParcelId{8}), std::logic_error);
    LLD_CHECK_THROWS(c.take_out_of_service(), std::logic_error);
    LLD_CHECK_EQ(c.state(), CompartmentState::occupied);
    LLD_CHECK(c.parcel() == ParcelId{7});
    c.release();
    c.take_out_of_service();
    LLD_CHECK_THROWS(c.release(), std::logic_error);  // a closed door is not "emptied" open
    LLD_CHECK_THROWS(c.occupy(ParcelId{9}), std::logic_error);
    LLD_CHECK_EQ(c.state(), CompartmentState::out_of_service);

    Parcel p(ParcelId{1}, {"alice", Size::small}, 1, "123456", start, start + hold);
    LLD_CHECK_THROWS(p.move_to(ParcelState::returned), std::logic_error);
    p.move_to(ParcelState::picked_up);
    LLD_CHECK_THROWS(p.move_to(ParcelState::expired), std::logic_error);
    LLD_CHECK_EQ(p.state(), ParcelState::picked_up);
    LLD_CHECK(!p.is_overdue(start + hold));  // only a waiting parcel can be overdue
}

// ---- ac_6: building a bank ----

LLD_TEST(ac_6_1_a_bank_needs_compartments_and_a_positive_hold_time) {
    ManualClock clock{start};
    ScriptedCodes codes{{}};
    LLD_CHECK_THROWS(LockerBank({}, hold, clock, codes), std::invalid_argument);
    LLD_CHECK_THROWS(LockerBank({Size::small}, 0s, clock, codes), std::invalid_argument);
    LLD_CHECK_THROWS(LockerBank({Size::small}, -1s, clock, codes), std::invalid_argument);
    const LockerBank bank({Size::medium, Size::small}, 1s, clock, codes);
    LLD_CHECK_EQ(bank.compartments().size(), std::size_t{2});
    LLD_CHECK_EQ(bank.compartment(1).size(), Size::medium);
    LLD_CHECK_EQ(bank.compartment(2).number(), CompartmentNumber{2});
    LLD_CHECK_THROWS(bank.compartment(3), std::out_of_range);
    LLD_CHECK_THROWS(bank.parcel(ParcelId{1}), std::out_of_range);
}
