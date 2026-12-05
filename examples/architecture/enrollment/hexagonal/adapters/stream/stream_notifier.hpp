#pragma once

#include <ostream>
#include <string_view>

#include "notifier.hpp"

namespace adapters {

// A driven adapter: stands in for an email gateway and writes each
// message as one line.
class StreamNotifier final : public core::Notifier {
public:
    // `out` must outlive the notifier.
    explicit StreamNotifier(std::ostream& out) : out_{&out} {}

    void notify(const domain::StudentId& to, std::string_view text) override;

private:
    std::ostream* out_;  // non-owning, never null
};

}  // namespace adapters
