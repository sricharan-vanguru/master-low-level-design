// CPP-09 example: implementation of the stand-in C library.
//
// Ownership: each Connection is allocated here and freed by
// connection_close. Thread safety: none.
#include "connection_api.hpp"

#include <string>

namespace lld::rule5::api {

struct Connection {
    std::string address;
};

namespace {
int open_count = 0;
}  // namespace

Connection* connection_open(const char* address) {
    if (address == nullptr || *address == '\0') return nullptr;
    ++open_count;
    return new Connection{address};
}

Connection* connection_duplicate(const Connection* connection) {
    if (connection == nullptr) return nullptr;
    ++open_count;
    return new Connection{connection->address};
}

void connection_close(Connection* connection) {
    if (connection == nullptr) return;
    --open_count;
    delete connection;
}

const char* connection_address(const Connection* connection) {
    return connection->address.c_str();
}

int open_connections() { return open_count; }

}  // namespace lld::rule5::api
