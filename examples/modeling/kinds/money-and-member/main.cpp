// MOD-02 example: an entity changes while its values are replaced, and a
// service applies the library's rules.
//
// Ownership: main owns the member and the service. Thread safety:
// single-threaded.
#include "email_address.hpp"
#include "late_fees.hpp"
#include "member.hpp"
#include "money.hpp"

#include <iostream>

using namespace lld::kinds;

int main() {
    // [snippet:usage]
    // parse returns a std::optional<EmailAddress>; `*` takes the address
    // out of it. That is safe only because this text is known to be valid:
    // `*` on an empty optional is undefined behaviour.
    Member ada("M-1", "Ada Byron", *EmailAddress::parse("ada@example.org"));
    // FeeSchedule{} uses the defaults written in the struct.
    const LateFeeService fees{FeeSchedule{}};  // 25 cents a day, 2 days' grace, $10 cap

    // Each call charges Ada and returns the fee: 1 day is within the grace,
    // 6 days is 4 charged days (100 cents), 90 days hits the $10 cap. Ada
    // now owes $11.00.
    std::cout << "returned 1 day late: charged " << fees.charge_late_return(ada, 1).text() << '\n';
    std::cout << "returned 6 days late: charged " << fees.charge_late_return(ada, 6).text() << '\n';
    std::cout << "returned 90 days late: charged " << fees.charge_late_return(ada, 90).text()
              << '\n';

    ada.rename("Ada Lovelace");  // the same member, with a new name
    ada.change_email(*EmailAddress::parse("ada@lovelace.example"));
    ada.pay(Money::cents(500));  // $5.00 of the $11.00 owed: allowed, so $6.00 is left
    std::cout << ada.id() << ' ' << ada.name() << " <" << ada.email().text() << "> owes "
              << ada.balance().text() << '\n';

    // An optional converts to true only if it holds a value; this text has
    // no '@', so parse returns an empty one and the answer is "no".
    std::cout << "\"ada.example.org\" is an e-mail address: "
              << (EmailAddress::parse("ada.example.org") ? "yes" : "no") << '\n';
    // [/snippet:usage]
}
