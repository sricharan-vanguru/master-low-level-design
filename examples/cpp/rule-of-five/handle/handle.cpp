// CPP-09 example: ConnectionHandle's special members.
//
// Ownership and thread safety: see handle.hpp.
#include "handle.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace lld::rule5 {

namespace {

api::Connection* open_or_throw(const std::string& address) {
    api::Connection* connection = api::connection_open(address.c_str());
    if (connection == nullptr) throw std::runtime_error("cannot open connection to '" + address + "'");
    return connection;
}

api::Connection* duplicate_or_throw(const api::Connection* connection) {
    if (connection == nullptr) return nullptr;  // copying a moved-from handle
    api::Connection* copy = api::connection_duplicate(connection);
    if (copy == nullptr) throw std::runtime_error("cannot duplicate connection");
    return copy;
}

}  // namespace

// [snippet:handle-impl]
// open_or_throw and duplicate_or_throw are small helpers defined just above:
// they call connection_open or connection_duplicate and throw
// std::runtime_error if the library returns nullptr. duplicate_or_throw
// returns nullptr, without throwing, when it is given nullptr.

// Opens the connection, or throws so that no handle without one exists.
ConnectionHandle::ConnectionHandle(const std::string& address) : conn_(open_or_throw(address)) {}

// Destructor: close what this handle owns. connection_close(nullptr) does
// nothing, so a moved-from handle is destroyed safely.
ConnectionHandle::~ConnectionHandle() { api::connection_close(conn_); }  // null-safe

// Copy constructor: ask the library for a second, independent connection.
// Copying a moved-from handle (null) gives another null handle.
ConnectionHandle::ConnectionHandle(const ConnectionHandle& other)
    : conn_(duplicate_or_throw(other.conn_)) {}

// Copy and swap: build the copy first (which may throw, leaving *this
// unchanged), then swap it in. The old connection is closed when `copy`
// is destroyed. Self-assignment is safe, if wasteful.
ConnectionHandle& ConnectionHandle::operator=(const ConnectionHandle& other) {
    ConnectionHandle copy(other);  // the risky step: may throw
    swap(copy);                    // cannot throw: *this gets the duplicate
    return *this;
}   // `copy` now holds our old connection, and its destructor closes it

// Move constructor: std::exchange returns other.conn_ and sets it to
// nullptr in one step, so the connection now has exactly one owner, this
// object. No library call, so nothing can fail.
ConnectionHandle::ConnectionHandle(ConnectionHandle&& other) noexcept
    : conn_(std::exchange(other.conn_, nullptr)) {}

// Move assignment: this handle may already own a connection, so it closes
// that first and then takes over other's. `this != &other` compares the
// two objects' addresses: for a = std::move(a) they are the same, and
// skipping the body keeps a from closing its own connection.
ConnectionHandle& ConnectionHandle::operator=(ConnectionHandle&& other) noexcept {
    if (this != &other) {
        api::connection_close(conn_);                 // release what we own
        conn_ = std::exchange(other.conn_, nullptr);  // take over theirs
    }
    return *this;
}
// [/snippet:handle-impl]

std::string ConnectionHandle::address() const { return api::connection_address(conn_); }

UniqueConnection open_unique(const std::string& address) {
    return UniqueConnection(open_or_throw(address));
}

}  // namespace lld::rule5
