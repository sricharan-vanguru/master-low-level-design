// CPP-08 exercise answer: predict the copies and moves, then run this program
// to check. Each step(n) line marks the start of statement (n).
//
// Ownership: every Buffer is a local owned by its scope.
// Thread safety: single-threaded.
#include "buffer.hpp"

#include <iostream>
#include <string>
#include <utility>

using lld::copymove::Buffer;

namespace {

void step(int n) { std::cout << '(' << n << ")\n"; }

// [snippet:exercise]
// Three helpers, which differ only in how the Buffer goes in or comes out:
// make returns a new 8-byte Buffer built in its return statement, inspect
// takes a const reference, and keep takes its parameter by value.
Buffer make(std::string name) { return Buffer(std::move(name), 8); }
std::size_t inspect(const Buffer& buffer) { return buffer.size(); }
std::size_t keep(Buffer buffer) { return buffer.size(); }

// Each step(n) prints (n) before statement n, so any line Buffer prints
// below (n) belongs to that statement.

void run() {
    step(1); Buffer a = make("a");
    step(2); inspect(a);
    step(3); keep(a);
    step(4); keep(std::move(a));
    Buffer b("b", 8);
    step(5); b = make("m");
    const Buffer c("c", 8);
    step(6); Buffer d = c;
    step(7); Buffer e = std::move(c);
    step(8); Buffer f = std::move(d);
}
// [/snippet:exercise]

}  // namespace

int main() { run(); }
