// CPP-09 example: an owner of a C library handle that needs all five special
// member functions (the Rule of Five), and two classes that need none (the
// Rule of Zero) because their members already manage themselves.
//
// Ownership: ConnectionHandle owns one api::Connection exclusively and
// closes it in its destructor; a copy owns a duplicate. UniqueConnection is
// a move-only owner built from std::unique_ptr. Session owns its members.
// Thread safety: none (the stand-in library is not thread-safe).
#pragma once

#include "connection_api.hpp"

#include <memory>
#include <string>
#include <utility>

namespace lld::rule5 {

// [snippet:handle]
// Invariant: conn_ is an open connection owned by this object, or nullptr
// after this object has been moved from. A moved-from handle may be
// destroyed, assigned to, copied (giving another empty handle), or asked
// valid(); nothing else.
// Wraps one connection from the C-style API above, so that the C++ rules
// for copying, moving, and destroying an object do the right thing to it.
// All five special members are declared here and defined in handle.cpp.
class ConnectionHandle {
public:
    // Throws std::runtime_error if the connection cannot be opened.
    explicit ConnectionHandle(const std::string& address);
    ~ConnectionHandle();  // closes the connection, if there is one

    // Copying makes a second, independent connection to the same address,
    // so each handle closes only its own.
    ConnectionHandle(const ConnectionHandle& other);             // duplicates
    ConnectionHandle& operator=(const ConnectionHandle& other);  // duplicates
    // Moving hands the one connection over and leaves the source null.
    ConnectionHandle(ConnectionHandle&& other) noexcept;         // takes over
    ConnectionHandle& operator=(ConnectionHandle&& other) noexcept;

    [[nodiscard]] bool valid() const noexcept { return conn_ != nullptr; }
    // Requires valid().
    [[nodiscard]] std::string address() const;

    // Exchanges the two handles' pointers: each object ends up owning what
    // the other owned. Nothing is opened or closed, so it cannot fail.
    void swap(ConnectionHandle& other) noexcept { std::swap(conn_, other.conn_); }

private:
    api::Connection* conn_;  // owned: this object must close it
};
// [/snippet:handle]

// [snippet:zero]
// Rule of Zero, part 1: a class whose members manage themselves declares no
// special members. Copying a Session copies the name and duplicates the
// connection; moving it moves both; destroying it closes the connection.
struct Session {
    std::string user;
    ConnectionHandle connection;
};

// Rule of Zero, part 2: when the resource should not be copied at all,
// std::unique_ptr with a custom deleter does all the work. The class is
// automatically move-only.
// A deleter: a tiny type with an operator(), so an object of it can be
// called like a function. unique_ptr calls it with the pointer it owns
// when it would otherwise use `delete`.
struct CloseConnection {
    void operator()(api::Connection* connection) const noexcept {
        api::connection_close(connection);
    }
};
// `using` gives the long type a short name. The second template argument
// tells unique_ptr to release with CloseConnection instead of delete.
using UniqueConnection = std::unique_ptr<api::Connection, CloseConnection>;

// Returns an owner that closes the connection when it is destroyed.
// Throws std::runtime_error if the connection cannot be opened.
UniqueConnection open_unique(const std::string& address);
// [/snippet:zero]

}  // namespace lld::rule5
