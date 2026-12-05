#pragma once

#include <ostream>
#include <string_view>

#include "gateways.hpp"

namespace adapters {

// Stands in for an email gateway and writes each message as one line.
class StreamNotifier final : public use_cases::Notifier {
public:
    // `out` must outlive the notifier.
    explicit StreamNotifier(std::ostream& out) : out_{&out} {}

    void notify(const entities::StudentId& to, std::string_view text) override;

private:
    std::ostream* out_;  // non-owning, never null
};

}  // namespace adapters
