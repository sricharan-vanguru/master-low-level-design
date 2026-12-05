#include "notifier_factory.hpp"

#include <stdexcept>

#include "silent_notifier.hpp"
#include "stream_notifier.hpp"

namespace app {

// [snippet:make-notifier]
// The one place that names both concrete notifier classes. Each case
// creates the object on the heap with std::make_unique and returns it.
std::unique_ptr<core::Notifier> make_notifier(NotifierChoice choice, std::ostream& out) {
    switch (choice) {
    // make_unique<StreamNotifier>(out) passes `out` to the StreamNotifier
    // constructor. The unique_ptr<StreamNotifier> it returns converts to the
    // unique_ptr<core::Notifier> return type, because a StreamNotifier is a
    // Notifier; ownership moves to the caller.
    case NotifierChoice::stream: return std::make_unique<adapters::StreamNotifier>(out);
    case NotifierChoice::none: return std::make_unique<SilentNotifier>();
    }
    // Not reached while every choice is handled above. Refuse rather than
    // guess: a rehearsal that quietly sent messages would be worse.
    throw std::invalid_argument{"make_notifier: unknown notifier choice"};
}
// [/snippet:make-notifier]

}  // namespace app
