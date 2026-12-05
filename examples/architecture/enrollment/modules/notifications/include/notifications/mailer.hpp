#pragma once

#include <ostream>

#include "enrollment/events.hpp"

namespace notifications {

// [snippet:mailer]
// The notifications module: it turns enrollment events into messages
// and sends them. It stands in for an email gateway and writes each
// message as one line. The enrollment module does not know it exists.
class Mailer {
public:
    // `out` must outlive the mailer.
    explicit Mailer(std::ostream& out) : out_{&out} {}

    void on(const enrollment::Event& event);

private:
    std::ostream* out_;  // non-owning, never null
};
// [/snippet:mailer]

}  // namespace notifications
