#include "stream_notifier.hpp"

namespace adapters {

void StreamNotifier::notify(const entities::StudentId& to, std::string_view text) {
    *out_ << "notify " << to << ": " << text << '\n';
}

}  // namespace adapters
