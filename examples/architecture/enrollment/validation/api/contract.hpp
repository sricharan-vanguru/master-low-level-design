#pragma once

#include <string>
#include <utility>
#include <vector>

namespace api {

// [snippet:contract]
// The error-reporting contract: what every reply can say, in a form a
// client program can act on. Codes are stable names; nothing here comes
// from an exception's message.
// This header is the whole promise to clients: every reply is one Reply,
// its outcome picks the HTTP-style status number, and to_json writes it.
// A client program tests the outcome name and the field problems, never
// a sentence, so the wording of a message can change without breaking it.

// The six kinds of answer. The numbers in the comments are what
// status_code returns for each one.
enum class Outcome {
    created,          // 201: the thing now exists
    ok,               // 200: done; detail says how
    invalid_request,  // 400: wrong in itself, without looking at stored data; lists every problem
    not_found,        // 404: an id names nothing stored; detail says which
    refused,          // 409: fine in itself, but refused given what is stored
    internal_error,   // 500: our fault; no details
};

// One thing wrong with one field of the request, such as
// {"capacity", "not_a_whole_number"}. An invalid request carries a list
// of these, so the client hears every problem in one reply.
struct FieldProblem {
    std::string field;    // the field's name as the client sent it
    std::string problem;  // "missing", "empty", "bad_format", "too_long", ...
};

// One reply. Which members matter depends on the outcome: detail for
// ok, not_found, and refused; problems for invalid_request; neither for
// created and internal_error. The builder functions below fill in the
// right ones, so callers do not have to remember this.
struct Reply {
    Outcome outcome = Outcome::ok;
    std::string detail;                  // for ok, not_found, and refused
    std::vector<FieldProblem> problems;  // for invalid_request
};

// One function per outcome, so every reply is built the same way.
// The strings and the list are taken by value and moved into the Reply,
// so a caller that passes a temporary pays for no extra copy.
// internal_error() takes nothing on purpose: there is no way to attach
// an exception's message to it, so none can reach the client.
Reply created();
Reply ok(std::string detail);
Reply invalid_request(std::vector<FieldProblem> problems);
Reply not_found(std::string what);
Reply refused(std::string why);
Reply internal_error();

// 201, 200, 400, 404, 409, or 500, as listed on the enum.
int status_code(Outcome outcome);
// {"result":"created"}, {"result":"seated"}, or an error object such as
// {"error":"refused","detail":"course_exists"}. Every string is escaped,
// because field names in problems can come straight from the client.
std::string to_json(const Reply& reply);
// [/snippet:contract]

}  // namespace api
