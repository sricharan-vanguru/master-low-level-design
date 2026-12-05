// CPP-08 example: which statements copy, which move, and which do neither.
//
// Ownership: every Buffer is a local owned by main's scope.
// Thread safety: single-threaded.
#include "buffer.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

using lld::copymove::Buffer;
using lld::copymove::counts;

namespace {

// Returns a new Buffer. The returned prvalue initializes the caller's object
// directly (guaranteed copy elision), so no copy or move happens.
Buffer make_buffer(std::string name, std::size_t size) { return Buffer(std::move(name), size); }

}  // namespace

int main() {
    // [snippet:basics]
    // Each numbered line prints the statement, and then Buffer prints which
    // operation (if any) the statement ran.
    Buffer a("a", 1024);  // the ordinary constructor: prints nothing

    std::cout << "1. Buffer b = a;\n";
    Buffer b = a;  // a is an lvalue: copy

    std::cout << "2. Buffer c = std::move(a);\n";
    Buffer c = std::move(a);  // std::move(a) is an rvalue: move
    // a still exists, but the move emptied it: its size is now 0.
    std::cout << "   a.size() = " << a.size() << ", c.size() = " << c.size() << '\n';

    std::cout << "3. b = c;\n";
    b = c;  // assignment from an lvalue: copy-assign

    std::cout << "4. b = make_buffer(\"report\", 64);\n";
    b = make_buffer("report", 64);  // assignment from a temporary: move-assign

    std::cout << "5. Buffer d = make_buffer(\"log\", 16);\n";
    Buffer d = make_buffer("log", 16);  // initialized directly: nothing printed

    std::cout << "6. Buffer e = std::move(frozen);  (frozen is const)\n";
    const Buffer frozen("frozen", 8);
    Buffer e = std::move(frozen);  // a const object cannot be moved from: copy
    // [/snippet:basics]

    // [snippet:vector]
    std::cout << "7. a vector that grows\n";
    lld::copymove::trace = false;  // stop printing; only count from here on
    counts = {};                   // reset both counters to 0
    std::vector<Buffer> shelf;
    // reserve(2) sets aside room for two Buffers (creating none), so the
    // first two push_backs fit and the third forces the vector to grow.
    shelf.reserve(2);
    shelf.push_back(d);              // copy
    shelf.push_back(std::move(e));   // move
    // Growing: the vector allocates a bigger block, moves the new "x" and
    // the two old elements into it, and frees the old block. Buffer's moves
    // are noexcept, so the vector is allowed to move rather than copy.
    shelf.push_back(Buffer("x", 8)); // move, and growing moves the first two
    std::cout << "   copies: " << counts.copies << ", moves: " << counts.moves << '\n';
    // [/snippet:vector]
}
