#include "tracer.hpp"

#include <iostream>

using lld::lifetime::Session;
using lld::lifetime::Tracer;

// [snippet:helper]
// `loan` is a local variable: it lives inside this function's braces only.
// It is created on its line, and destroyed automatically when the function
// returns, after the last line has run.
void lend_book() {
    std::cout << "lend_book starts\n";
    Tracer loan("loan");
    std::cout << "lend_book returns\n";
}  // `loan` is destroyed here, at the function's closing brace
// [/snippet:helper]

int main() {
    // [snippet:usage]
    std::cout << "main starts\n";
    Tracer catalog("catalog");  // lives until the end of main
    {
        // A bare pair of braces starts a new scope. Anything declared inside
        // is destroyed at the closing brace, even though main goes on.
        std::cout << "inner scope starts\n";
        Tracer member("member");
        std::cout << "inner scope ends\n";
    }  // `member` is destroyed here
    lend_book();  // `loan` is created and destroyed inside the call
    std::cout << "temporary:\n";
    // No variable name, so no object to keep: the Tracer is built, then
    // destroyed when the statement finishes, at the semicolon.
    Tracer("receipt");  // a temporary, destroyed at the end of this statement
    std::cout << "session:\n";
    // Session (defined in tracer.hpp) is a class with two Tracer members,
    // log_ named "session.log" and cache_ named "session.cache", declared
    // in that order. Its constructor and destructor bodies each print a line.
    Session session;
    std::cout << "main ends\n";
    // At main's closing brace, the objects still alive are destroyed in the
    // reverse order of their creation: `session` first, then `catalog`.
    // [/snippet:usage]
}
