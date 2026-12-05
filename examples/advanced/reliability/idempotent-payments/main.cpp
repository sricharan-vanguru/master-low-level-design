#include "fake_provider.hpp"
#include "payments.hpp"
#include "recent_ids.hpp"
#include "retry.hpp"

#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <thread>

using namespace std::chrono_literals;
using pay::ChargeRequest;
using pay::FakeProvider;
using pay::Outcome;
using pay::Receipt;

namespace {

class ThreadSleeper final : public pay::Sleeper {
public:
    void sleep_for(std::chrono::milliseconds delay) override { std::this_thread::sleep_for(delay); }
};

const char* describe(Outcome outcome) { return outcome == Outcome::charged ? "charged" : "declined"; }

}  // namespace

// [snippet:main]
// Six short scenes against one stub provider. Amounts are in cents, and
// the ' in 500'00 or 42'00 is only a digit separator for the reader:
// 500'00 is 50000 cents, 500.00. ThreadSleeper (really sleeps) and
// describe (an Outcome as text) are small helpers defined above main.
int main() {
    using Fault = FakeProvider::Fault;  // a short name for the nested enum
    FakeProvider provider(500'00);  // declines anything above 500.00

    // 1. Retrying without a key: the first reply is lost, so the shop tries
    // again, and the provider, which cannot tell, charges a second time.
    provider.script({Fault::lose_response});
    const ChargeRequest unkeyed{"", "alice", 42'00};  // key, account, amount
    try {
        // charge is [[nodiscard]]; static_cast<void> says "result ignored on
        // purpose". The first call charges and then throws: reply lost.
        static_cast<void>(provider.charge(unkeyed));
    } catch (const pay::TransientFailure&) {
        static_cast<void>(provider.charge(unkeyed));  // "it timed out, try again"
    }
    std::cout << "no key, retried once: alice charged " << provider.charges_to("alice") << " times\n";

    // 2. The same failure with a key and the retrying charger.
    ThreadSleeper sleeper;
    // A random number engine, seeded from std::random_device so each run
    // differs, and a distribution that turns its output into a double from
    // 0.0 up to (not including) 1.0: the jitter fraction.
    std::mt19937 engine{std::random_device{}()};
    std::uniform_real_distribution<double> fraction(0.0, 1.0);
    // 4 attempts, waits capped at 5, 10, 20 ms (5ms is a chrono literal).
    // The lambda [&] uses `fraction` and `engine` by reference. Those two,
    // the provider, and the sleeper were all made before the charger, so
    // they are destroyed after it and outlive it, as the charger requires.
    pay::RetryingCharger charger(provider, pay::RetryPolicy{4, 5ms, 40ms}, sleeper,
                                 [&] { return fraction(engine); });

    // One lost reply: attempt 1 charges as ch-3 but throws; attempt 2 is a
    // repeat of the key and gets ch-3 back, with no second charge.
    provider.script({Fault::lose_response});
    const ChargeRequest order_1042{"order-1042", "bob", 42'00};
    const Receipt paid = charger.charge(order_1042);
    std::cout << "key order-1042: " << describe(paid.outcome) << " as " << paid.charge_id
              << ", bob charged " << provider.charges_to("bob") << " time\n";

    // 3. Every reply lost: the charger gives up, and the outcome is unknown.
    // Asking again later with the same key gets the original answer.
    provider.script({Fault::lose_response, Fault::lose_response, Fault::lose_response,
                     Fault::lose_response});
    const ChargeRequest order_1043{"order-1043", "carol", 18'50};
    // Counting calls before and after shows how many the charger made.
    const int calls_before_1043 = provider.calls();
    try {
        // Attempt 1 charges as ch-4 and loses the reply; attempts 2 to 4 are
        // answered from the record but lose the reply too. Then it gives up.
        static_cast<void>(charger.charge(order_1043));
    } catch (const pay::TransientFailure& failure) {
        std::cout << "key order-1043: gave up after " << provider.calls() - calls_before_1043
                  << " attempts (" << failure.what() << ")\n";
    }
    const Receipt later = charger.charge(order_1043);  // script used up: no fault now
    std::cout << "key order-1043, asked again later: " << describe(later.outcome) << " as "
              << later.charge_id << ", carol charged " << provider.charges_to("carol") << " time\n";

    // 4. A decline is an answer: it is not retried.
    const int calls_before = provider.calls();
    // The braces build a temporary ChargeRequest that lives until the end
    // of this statement. 900.00 is above the 500.00 limit: declined.
    const Receipt declined = charger.charge({"order-1044", "dave", 900'00});
    std::cout << "key order-1044: " << describe(declined.outcome) << " after "
              << provider.calls() - calls_before << " call\n";

    // 5. The same key for a different payment is a bug, and is refused.
    // The charger does not catch KeyReused, so it reaches this catch after
    // a single call.
    try {
        static_cast<void>(charger.charge({"order-1042", "bob", 99'00}));
    } catch (const pay::KeyReused& error) {
        std::cout << "key order-1042 for 99.00: refused, " << error.what() << '\n';
    }

    // 6. Notifications delivered at least once: repeats are ignored.
    pay::RecentIds seen(1000);
    // The loop walks a brace list of three ids; each is copied into the
    // std::string `event`. The ?: picks the message: the first evt-7 and
    // evt-8 are new, the second evt-7 is a repeat.
    for (const std::string event : {"evt-7", "evt-8", "evt-7"}) {
        std::cout << "notification " << event << ": "
                  << (seen.first_time(event) ? "receipt email sent" : "repeat, ignored") << '\n';
    }
}
// [/snippet:main]
