#pragma once

#include <string>
#include <string_view>

#include "enrollment_service.hpp"

namespace presentation {

// [snippet:console]
// The registrar's console: turns a command line into one call on the
// application layer, and the result into a reply. It holds no rules.
class Console {
public:
    // `service` must outlive the console.
    explicit Console(application::EnrollmentService& service) : service_{&service} {}

    // Runs one command line and returns the reply, "ok: ..." or "refused: ...".
    std::string run(std::string_view line);

private:
    application::EnrollmentService* service_;  // non-owning, never null
};
// [/snippet:console]

}  // namespace presentation
