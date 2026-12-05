#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "greeting.hpp"
#include "overbuilt.hpp"
#include "sender.hpp"

namespace {
// Stands in for an email client.
class TerminalSender final : public MessageSender {
public:
    void send(std::string_view address, std::string_view text) override {
        std::cout << "  to " << address << ": " << text << '\n';
    }
};
}  // namespace

int main() {
    const std::vector<NewUser> users{{"Kim", 14}, {"Lee", 1}, {"", 30}};

    // [snippet:usage]
    // `users` (made above this snippet) holds Kim with 14 days, Lee with 1,
    // and a user with no name and 30 days: the plural, the singular, and
    // the missing name. The right-sized version is one call per user.
    std::cout << "right-sized:\n";
    for (const NewUser& user : users) {
        std::cout << "  " << welcome_message(user) << '\n';
    }

    // The over-built version needs a service built first. greet takes an
    // overbuilt::User, a different type, so {user.name, user.trial_days}
    // builds one from the same two fields (copying the name).
    std::cout << "overbuilt:\n";
    const overbuilt::GreetingService service = overbuilt::make_default_greeting_service();
    for (const NewUser& user : users) {
        std::cout << "  " << service.greet({user.name, user.trial_days}) << '\n';
    }
    // [/snippet:usage]

    std::cout << "sent:\n";
    TerminalSender sender;
    send_welcome(users.front(), "kim@example.com", sender);
}
