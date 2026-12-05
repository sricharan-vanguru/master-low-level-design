// [snippet:main]
#include "level.hpp"
#include "logger.hpp"
#include "policies.hpp"

#include <iostream>
#include <string>
#include <string_view>

using namespace logging;

// Names for the combinations a program uses keep the long template
// arguments in one place.
// ConsoleLog leaves out the last two arguments, so it gets the defaults:
// SingleThreaded (no lock) and Level::debug (every level kept).
// AuditLog spells all four: JSON lines kept in memory, safe to share between
// threads, and only info and above kept.
using ConsoleLog = Logger<PlainFormat, StreamSink>;
using AuditLog = Logger<JsonFormat, MemorySink, MutexLocked, Level::info>;

int main() {
    // The temporary StreamSink is moved into the logger. It points at
    // std::cout, which lives until the program ends, so it never dangles.
    ConsoleLog console(StreamSink{std::cout});
    console.info("service started");
    console.debug("cache warmed");  // kept: ConsoleLog's minimum is debug
    console.flush();  // StreamSink has flush(), so this flushes std::cout

    AuditLog audit(MemorySink{});
    // Below AuditLog's minimum (info): in this logger, log<Level::debug>
    // was compiled with an empty body, so the call does nothing.
    audit.debug("not kept: below the minimum level");
    // Counts how many times the message-building lambda really runs. [&]
    // lets the lambda change `built` itself, not a copy. The level is
    // dropped, so the lambda is never called and `built` stays 0.
    int built = 0;
    audit.log_with<Level::debug>([&] {
        ++built;
        return std::string("an expensive debug message");
    });
    // R"( ... )" is a raw string: everything between the brackets is taken
    // as written, so the double quotes around kim need no backslashes.
    audit.warning(R"(user "kim" failed to sign in)");
    // In an ordinary string literal, \t stands for one tab character. The
    // JSON format writes it back as the two characters \t, as JSON requires.
    audit.error("disk\tfull");
    // Two lines kept (the warning and the error), and 0 messages built.
    std::cout << "audit lines: " << audit.sink().lines().size()
              << ", debug messages built: " << built << '\n';
    // sink() gives read-only access to the MemorySink inside the logger.
    // Safe without the lock here, because no other thread is logging.
    for (const std::string& line : audit.sink().lines()) std::cout << line << '\n';

    // A sink chosen at run time, inside a logger whose other choices are
    // fixed at compile time.
    const bool to_console = true;  // in a real program: from configuration
    std::string kept;
    // The lambda becomes the CallbackSink's std::function. It captures
    // to_console and kept by reference ([&]); that is safe because `routed`
    // is declared after them, so it is destroyed before they are.
    Logger<PlainFormat, CallbackSink> routed(CallbackSink{[&](std::string_view line) {
        if (to_console) {
            std::cout << "routed: " << line << '\n';
        } else {
            kept += line;
        }
    }});
    // Formatted by PlainFormat, then handed to the lambda, which prints
    // "routed: [warning] battery low".
    routed.warning("battery low");
}
// [/snippet:main]
