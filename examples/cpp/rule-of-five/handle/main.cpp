// CPP-09 example: what each special member of ConnectionHandle does to the
// number of open connections.
//
// Ownership: all handles are locals owned by main's scopes.
// Thread safety: single-threaded.
#include "handle.hpp"

#include <iostream>
#include <utility>

using lld::rule5::ConnectionHandle;
using lld::rule5::Session;
using lld::rule5::api::open_connections;

int main() {
    std::cout << std::boolalpha;
    // [snippet:usage]
    // open_connections() asks the stand-in library how many connections are
    // open right now, so each line shows what the statement above it did.
    // main set std::boolalpha before this snippet, so bools print as words.
    {
        ConnectionHandle primary("db.library.local");
        std::cout << "after open:  " << open_connections() << " open\n";

        ConnectionHandle copy = primary;  // duplicates: a second connection
        std::cout << "after copy:  " << open_connections() << " open, same address: "
                  << (copy.address() == primary.address()) << '\n';

        // primary is left null, so primary.valid() is false.
        ConnectionHandle moved = std::move(primary);  // takes over: no new connection
        std::cout << "after move:  " << open_connections() << " open, primary valid: "
                  << primary.valid() << '\n';

        // Session{"ada", moved} fills the two members in order. `moved` is a
        // named object, so the connection member is copy-constructed from
        // it: the open count rises to 3.
        Session session{"ada", moved};  // Rule of Zero: copying the member duplicates
        std::cout << "in session:  " << open_connections() << " open\n";
    }   // session, moved, copy, primary destroyed: three closes, primary had none
    std::cout << "after scope: " << open_connections() << " open\n";

    {
        // `unique` is a UniqueConnection; its deleter closes the connection
        // when the block ends.
        auto unique = lld::rule5::open_unique("cache.library.local");
        std::cout << "unique:      " << open_connections() << " open\n";
    }
    std::cout << "after scope: " << open_connections() << " open\n";
    // [/snippet:usage]
}
