#include "mail_outbox.hpp"

namespace infrastructure {

void MailOutbox::send(const domain::StudentId& to, std::string_view text) {
    *out_ << "notify " << to << ": " << text << '\n';
}

}  // namespace infrastructure
