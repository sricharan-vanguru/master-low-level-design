#pragma once

#include "level.hpp"
#include "policies.hpp"

#include <concepts>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace logging {

// [snippet:logger]
// A logger assembled from three independent policies and a minimum level,
// all chosen when the code is compiled:
//   Format   how a line looks          (PlainFormat, JsonFormat)
//   Sink     where lines go            (MemorySink, StreamSink, CallbackSink)
//   Locking  whether threads may share (SingleThreaded, MutexLocked)
//   Min      the lowest level kept; lower levels compile to nothing
//
// Each combination is a different type with no virtual calls.
// Thread safety: as the Locking policy says; formatting happens outside
// the lock, so a format must be safe to call from several threads at once
// (the formats here hold no data). Ownership: the logger owns
// its sink by value; a StreamSink inside refers to a stream it does not own.
//
// Reading the template header: `LogFormat Format` is short for "a type
// parameter Format that must satisfy LogFormat", so a wrong type is
// rejected where Logger<...> is named. `Level Min` is not a type but a
// value of the enum Level, fixed at compile time. `= SingleThreaded` and
// `= Level::debug` are defaults used when a program leaves them out.
template <LogFormat Format, LogSink Sink, LockingPolicy Locking = SingleThreaded,
          Level Min = Level::debug>
class Logger {
public:
    // The sink is taken by value and moved into sink_, so a caller can
    // pass a temporary such as MemorySink{}. format_ and locking_ are not
    // mentioned, so they are made with no arguments, which is why the
    // concepts ask for std::default_initializable.
    explicit Logger(Sink sink) : sink_(std::move(sink)) {}

    // Logs one message at level L, chosen at compile time: a caller writes
    // log<Level::info>("text"). Formats the line, then writes it under the
    // lock. If format or write throws (for example std::bad_alloc), the
    // exception passes to the caller; a lock already taken is still
    // released, by the Guard's destructor.
    template <Level L>
    void log(std::string_view message) {
        // `if constexpr` is decided while compiling, not while running. If
        // L is below Min, the compiler throws the whole block away: this
        // version of log<L> has an empty body and does no work at all.
        // Enum class values compare by their order in Level, debug lowest.
        if constexpr (L >= Min) {
            std::string line;  // starts empty; the format appends to it
            format_.format(L, message, line);  // outside the lock
            // A local Guard object: it takes the lock here, and its
            // destructor releases it at the closing brace of this block.
            // `typename` tells the compiler that Locking::Guard names a
            // type, which it cannot know before Locking is chosen.
            const typename Locking::Guard guard(locking_);
            // Passes a std::string_view, the type LogSink tested, rather than
            // the std::string itself, so the logger uses only what it checked.
            sink_.write(std::string_view{line});  // exactly what LogSink checks
        }
    }

    // Builds the message only if level L is kept, so an expensive message
    // costs nothing when its level is compiled out.
    // make_message is anything callable with no arguments (usually a
    // lambda) that returns something convertible to std::string. The caller
    // names L, and the compiler works out MakeMessage from the argument:
    // log_with<Level::debug>([&] { return build_report(); }).
    // `MakeMessage&&` here accepts both a named lambda and a temporary one.
    // The requires clause checks exactly what the body does: call it as a
    // named object (MakeMessage&), and turn the result into a std::string.
    template <Level L, typename MakeMessage>
        requires std::invocable<MakeMessage&> &&
                 std::convertible_to<std::invoke_result_t<MakeMessage&>, std::string>
    void log_with(MakeMessage&& make_message) {
        if constexpr (L >= Min) {
            // Only reached for a kept level: std::invoke calls the function,
            // as make_message() would, and its result becomes the message.
            const std::string message = std::invoke(make_message);
            log<L>(message);  // the std::string converts to a string_view
        }
    }

    void debug(std::string_view message) { log<Level::debug>(message); }
    void info(std::string_view message) { log<Level::info>(message); }
    void warning(std::string_view message) { log<Level::warning>(message); }
    void error(std::string_view message) { log<Level::error>(message); }

    // Flushes the sink if it can be flushed; otherwise does nothing.
    // The condition is a requires-expression used as a compile-time bool:
    // true if s.flush() would compile for this Sink, false if not. For a
    // false answer the block is discarded, so a sink without flush compiles.
    void flush() {
        if constexpr (requires(Sink& s) { s.flush(); }) {
            // Locked like write, so a flush never runs during another write.
            const typename Locking::Guard guard(locking_);
            sink_.flush();
        }
    }

    // For reading a MemorySink in tests. Not locked: call it only when no
    // other thread is logging.
    [[nodiscard]] const Sink& sink() const noexcept { return sink_; }

private:
    // [[no_unique_address]] lets a member with no data (PlainFormat,
    // SingleThreaded) take no bytes of its own. MutexLocked holds a mutex,
    // so it still takes the mutex's space.
    [[no_unique_address]] Format format_;
    [[no_unique_address]] Locking locking_;
    Sink sink_;
};
// [/snippet:logger]

}  // namespace logging
