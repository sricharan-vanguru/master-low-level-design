// PRC-06: checks that each reworked snippet does what its comments say.
#include "csv_writer.hpp"
#include "late_fee.hpp"
#include "lld_test.hpp"
#include "passwords.hpp"
#include "reading_format.hpp"
#include "report_card.hpp"
#include "sales_export.hpp"
#include "trip_check.hpp"

#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using namespace prc_smell_fixed;

// Checked by the compiler, not when the tests run: the kiosk's swapped call
// (two days the wrong way round) does not compile, and braces refuse to make
// Pence from a double, because that would be a narrowing conversion.
static_assert(std::is_invocable_v<decltype(&late_fee), const Loan&, LibraryDay, const FeeRule&>);
static_assert(!std::is_invocable_v<decltype(&late_fee), LibraryDay, Loan, const FeeRule&>);
static_assert(!std::is_invocable_v<decltype(&late_fee), LibraryDay, LibraryDay, const FeeRule&>);

template <class T>
concept pence_from_braces = requires(T amount) { Pence{amount}; };
static_assert(pence_from_braces<std::int64_t>);
static_assert(!pence_from_braces<double>);

LLD_TEST(late_fee_charges_per_day_up_to_the_cap) {
    const Loan loan{LibraryDay{10}};
    LLD_CHECK_EQ(fee_at_desk(loan, LibraryDay{9}).value, 0);
    LLD_CHECK_EQ(fee_at_desk(loan, LibraryDay{10}).value, 0);
    LLD_CHECK_EQ(fee_at_desk(loan, LibraryDay{13}).value, 75);
    LLD_CHECK_EQ(fee_at_desk(loan, LibraryDay{30}).value, 500);
    LLD_CHECK_EQ(fee_at_desk(loan, LibraryDay{50}).value, 500);
}

LLD_TEST(student_average_rounds_down_and_caps_a_resit) {
    const Student ana("Ana", {61, 64}, false);
    LLD_CHECK_EQ(ana.average(), 62);
    const Student ben("Ben", {70, 71}, true);
    LLD_CHECK_EQ(ben.average(), 40);
    LLD_CHECK(ben.passed());
    const Student cal("Cal", {}, false);
    LLD_CHECK_EQ(cal.average(), 0);
    LLD_CHECK(!cal.passed());
    const ReportCardPrinter printer("Hill School");
    LLD_CHECK_EQ(printer.line_for(ana), std::string("Ana: 62 pass"));
    LLD_CHECK_EQ(printer.line_for(cal), std::string("Cal: 0 fail"));
    LLD_CHECK_THROWS(Student("Dee", {101}, false), std::invalid_argument);
}

LLD_TEST(one_password_policy_for_every_place) {
    LLD_CHECK_EQ(signup_problem("abc1").value_or(""),
                 std::string("Your password must be at least 8 characters."));
    LLD_CHECK_EQ(signup_problem("abcdefgh").value_or(""),
                 std::string("Your password must include at least one digit."));
    LLD_CHECK(!signup_problem("abcdefg1"));
    LLD_CHECK(can_change_password("abcdefg1", "abcdefg2"));
    LLD_CHECK(!can_change_password("abcdefg1", "abcdefg1"));
    LLD_CHECK(!import_row_accepted("ana@example.com", "abcdefgh"));
    LLD_CHECK(import_row_accepted("ana@example.com", "abcdefg1"));
    LLD_CHECK_EQ(site_policy.help(),
                 std::string("Use 8 or more characters, including at least one digit."));
    const PasswordPolicy longer{.min_length = 12, .needs_digit = false};
    LLD_CHECK_EQ(longer.help(), std::string("Use 12 or more characters."));
    LLD_CHECK(longer.problem("abcdefgh").has_value());
}

LLD_TEST(sales_export_options_give_both_layouts) {
    const std::vector<Sale> sales{{"tea", 250}, {"cake", 300}};
    std::ostringstream text;
    end_of_day(text, sales);
    LLD_CHECK_EQ(text.str(), std::string("cake: 300 cents\ntea: 250 cents\nTotal: 550 cents\n"));
    std::ostringstream csv;
    accounts_feed(csv, sales);
    LLD_CHECK_EQ(csv.str(), std::string("tea,250\ncake,300\n"));
}

LLD_TEST(driver_may_take_trip_only_when_every_rule_holds) {
    const Date expiry{2026, 12, 31};
    const Driver ready(Vehicle(4, Insurance(expiry, true)), false);
    LLD_CHECK(may_take(ready, Date{2026, 12, 31}, 4));
    LLD_CHECK(!may_take(ready, Date{2027, 1, 1}, 1));  // insurance expired
    LLD_CHECK(!may_take(ready, Date{2026, 6, 1}, 5));  // too few seats
    const Driver suspended(Vehicle(4, Insurance(expiry, true)), true);
    LLD_CHECK(!may_take(suspended, Date{2026, 6, 1}, 1));
    const Driver private_cover(Vehicle(4, Insurance(expiry, false)), false);
    LLD_CHECK(!may_take(private_cover, Date{2026, 6, 1}, 1));
}

LLD_TEST(csv_writer_writes_the_header_first_and_refuses_short_rows) {
    std::ostringstream out;
    export_members(out);
    LLD_CHECK_EQ(out.str(), std::string("name,email\nAna,ana@example.com\n"));
    std::ostringstream other;
    CsvWriter writer(other, {"name", "email"});
    LLD_CHECK_THROWS(writer.write_row({"Ben"}), std::invalid_argument);
    LLD_CHECK_EQ(other.str(), std::string("name,email\n"));
    LLD_CHECK_THROWS(CsvWriter(other, {}), std::invalid_argument);
}

LLD_TEST(display_text_has_one_digit_after_the_point) {
    LLD_CHECK_EQ(display_text(21.0), std::string("21.0 C"));
    LLD_CHECK_EQ(display_text(-3.46), std::string("-3.5 C"));
}
