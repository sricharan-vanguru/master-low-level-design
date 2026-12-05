#pragma once

// The storage port and its two implementations. The port's comments are
// its contract: tests/store_contract.hpp checks every promise made here,
// against every implementation.

#include "lockers.hpp"

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace lockers {

// [snippet:port]
// Thrown by add() when the code, or the compartment, is already reserved.
// A type of its own, so a caller or a test can catch exactly this error.
// The `using` line borrows runtime_error's constructors, so
// AlreadyReserved("message") works with no constructor written here.
class AlreadyReserved : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The storage port: what the service needs from any place that keeps
// reservations. An interface, so the service works with MemoryStore in
// tests and FileStore in the real locker without knowing which it has.
// The comments on each function are the contract every store must keep.
// Codes are passed as std::string_view: a read-only view of the
// caller's characters, so no copy is made just to look a code up.
class ReservationStore {
public:
    // Virtual, so a store owned through a ReservationStore pointer (as the
    // contract tests do with std::unique_ptr) is destroyed correctly.
    virtual ~ReservationStore() = default;

    // Keeps the reservation. Throws AlreadyReserved, and changes nothing,
    // if its code or its compartment is already in use. Throws
    // std::invalid_argument, and changes nothing, if the code is empty or
    // contains whitespace. A removed reservation's code and compartment
    // can be used again.
    virtual void add(const Reservation& reservation) = 0;
    // The reservation with exactly this code, if there is one.
    // Returns a copy inside std::optional, or an empty optional.
    [[nodiscard]] virtual std::optional<Reservation> find(std::string_view code) const = 0;
    // Removes the reservation with this code; false if there was none.
    virtual bool remove(std::string_view code) = 0;
    // Every reservation, in compartment order.
    // Returned by value: the caller gets its own vector, which later
    // changes to the store do not affect.
    [[nodiscard]] virtual std::vector<Reservation> all() const = 0;
};
// [/snippet:port]

// Keeps reservations in memory. For tests, and for a locker that may
// forget its reservations when it restarts, which no real one may.
class MemoryStore final : public ReservationStore {
public:
    void add(const Reservation& reservation) override;
    [[nodiscard]] std::optional<Reservation> find(std::string_view code) const override;
    bool remove(std::string_view code) override;
    [[nodiscard]] std::vector<Reservation> all() const override;

private:
    std::map<std::string, Reservation, std::less<>> by_code_;
};

// [snippet:file-store]
// Keeps reservations in a text file, one per line, so they survive a
// restart. Each change rewrites the file: a temporary file is written
// and then renamed over the old one, so if the program crashes, the
// file is either the old one or the new one. That is not enough for a
// power cut: the data must also be flushed to the disk (fsync on POSIX)
// before and after the rename, which standard C++ cannot do and this
// example does not. Throws std::runtime_error if the file cannot be
// read or written, or if a line in it is malformed.
// `final`: no class may derive from FileStore.
class FileStore final : public ReservationStore {
public:
    // Opens the store kept in `path` and reads it all into memory. A file
    // that does not exist yet means an empty store (a new locker). Throws
    // std::runtime_error if the file exists but cannot be read, or if a
    // line in it is malformed. `explicit`: a path does not silently turn
    // into a FileStore.
    explicit FileStore(std::filesystem::path path);

    void add(const Reservation& reservation) override;
    [[nodiscard]] std::optional<Reservation> find(std::string_view code) const override;
    bool remove(std::string_view code) override;
    [[nodiscard]] std::vector<Reservation> all() const override;

private:
    // Declared before cache_, so it is set first: the constructor uses
    // path_ to load cache_.
    std::filesystem::path path_;
    // Reads (find, all) answer from this copy in memory; changes update it
    // and rewrite the file. It also does
    // the rule checks, so both stores refuse exactly the same things.
    MemoryStore cache_;  // the file's contents, loaded once
};
// [/snippet:file-store]

}  // namespace lockers
