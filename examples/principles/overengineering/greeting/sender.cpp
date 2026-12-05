#include "sender.hpp"

#include <stdexcept>

void send_welcome(const NewUser& user, std::string_view address, MessageSender& sender) {
    if (address.empty()) {
        throw std::invalid_argument{"a welcome message needs an address"};
    }
    sender.send(address, welcome_message(user));
}
