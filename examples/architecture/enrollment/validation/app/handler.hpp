#pragma once

#include <exception>
#include <ostream>
#include <string>
#include <string_view>

#include "contract.hpp"
#include "enrollment_service.hpp"

namespace app {

// [snippet:answer]
// Runs one request's work and writes the reply as "STATUS JSON". Any
// exception is our fault, not the client's: the reply says only
// internal_error, and the details go to the log, never to the client.
// Work is any callable that takes nothing and returns an api::Reply,
// usually a lambda; `Work&&` accepts it whether it is a temporary or a
// named variable. The log stream is borrowed by reference: answer writes
// to it but does not own it. This is the one place exceptions are caught,
// so the code below it (route, the boundary, the service) never needs a
// try block of its own.
template <typename Work>
std::string answer(Work&& work, std::ostream& log) {
    api::Reply reply;  // default: outcome ok; always replaced below
    try {
        reply = work();  // the request's real work, which may throw
    } catch (const std::exception& failure) {
        // Every standard exception, and any derived from std::exception,
        // lands here. what() is its message: written to the log only.
        log << "internal error: " << failure.what() << '\n';
        reply = api::internal_error();
    } catch (...) {
        // `...` catches anything else that was thrown, such as an int.
        // There is no message to read, so the log says only that.
        log << "internal error: an exception not derived from std::exception\n";
        reply = api::internal_error();
    }
    // Writing the reply is outside the try: if even that throws, the
    // caller's own handler, or std::terminate, has to deal with it.
    // For example "409 {"error":"refused","detail":"course_exists"}".
    return std::to_string(api::status_code(reply.outcome)) + ' ' + api::to_json(reply);
}
// [/snippet:answer]

// Handles "POST /courses QUERY" and "POST /enroll QUERY".
// The entry point main calls: it runs route inside answer, so every
// request gets a "STATUS JSON" line, whatever happens. Exceptions are
// logged to `log` (main passes std::cerr), never put in the reply.
std::string handle(EnrollmentService& service, std::string_view request, std::ostream& log);

}  // namespace app
