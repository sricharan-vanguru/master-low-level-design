// CPP-09 example: a stand-in for a C library that hands out connection
// handles. Real C libraries (databases, sockets, graphics) have the same
// shape: open returns a handle, close releases it, and a duplicate function
// makes a second, independent handle.
//
// Ownership: whoever receives a handle from connection_open or
// connection_duplicate must pass it to connection_close exactly once.
// Thread safety: none; the open-handle count is unsynchronized.
#pragma once

namespace lld::rule5::api {

struct Connection;  // opaque: callers only ever hold pointers

// [snippet:api]
// A C-style interface: plain functions and raw pointers, with no
// destructors to help. Each handle from connection_open or
// connection_duplicate must be passed to connection_close exactly once.
// Connection is only declared, never defined here, so callers can hold
// a Connection* but cannot look inside one.
//
// Returns nullptr if address is empty.
Connection* connection_open(const char* address);
// Returns a new handle to the same address, or nullptr if out of resources.
// (This stand-in only returns nullptr when `connection` is null.)
Connection* connection_duplicate(const Connection* connection);
// Releases a handle. Passing nullptr does nothing.
void connection_close(Connection* connection);
// The address the connection was opened with. Requires a non-null handle.
const char* connection_address(const Connection* connection);
// [/snippet:api]

// For tests and the demo: handles opened and not yet closed.
int open_connections();

}  // namespace lld::rule5::api
