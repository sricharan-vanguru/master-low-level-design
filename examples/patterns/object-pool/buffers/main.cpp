#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "buffer_pool.hpp"

int main() {
    // [snippet:reuse]
    // The simplest reuse needs no pool: one string, kept outside the loop.
    // clear() empties it; the major standard libraries keep its capacity, so
    // later lines reuse the memory.
    std::string line;
    // The loop runs over a brace list of two names; each is a string_view,
    // a cheap view of the literal text.
    for (const std::string_view name : {"ana", "raj"}) {
        line.clear();  // empty the text, keep the memory
        line += "hello, ";
        line += name;
        std::cout << line << '\n';
    }
    // [/snippet:reuse]

    // [snippet:usage]
    BufferPool pool{2, 32};  // two buffers of 32 bytes, allocated now and only now
    // Remembers where the first buffer lives, to show later that the same
    // memory is lent again. Only the address is kept, never read through.
    const char* first_address = nullptr;
    {  // an inner block, so the leases end at its closing brace
        std::optional<BufferPool::Lease> first = pool.try_acquire();   // buffer 0
        std::optional<BufferPool::Lease> second = pool.try_acquire();  // buffer 1
        // Both buffers are lent out, so this optional is empty.
        const std::optional<BufferPool::Lease> third = pool.try_acquire();
        // An optional converts to true only if it holds a lease.
        std::cout << "lent out " << 2 - pool.available() << " of 2; a third request gets: "
                  << (third ? "a buffer" : "nothing") << '\n';

        // first-> reaches the Lease inside the optional. That is safe only
        // because first is known to hold one; on an empty optional it would
        // be undefined behaviour. write_message copies "hello" into the
        // buffer's bytes and returns 5, the number of bytes written.
        const std::size_t length = write_message(first->bytes(), "hello");
        // A string_view of just the first `length` bytes of the buffer.
        std::cout << "first buffer holds: " << std::string_view{first->bytes().data(), length} << '\n';
        first_address = first->bytes().data();
    }  // the leases end here, in reverse order, and give their buffers back
    std::cout << "after the leases end, available: " << pool.available() << '\n';

    // Buffer 0 was given back last, so it is on top of the free stack and is
    // lent again; give_back has already wiped it.
    const std::optional<BufferPool::Lease> again = pool.try_acquire();
    // [/snippet:usage]
    std::cout << "the next lease reuses the same buffer: " << (again->bytes().data() == first_address ? "yes" : "no")
              << '\n';
    std::cout << "and it was wiped: " << (again->bytes()[0] == '\0' ? "yes" : "no") << '\n';
}
