#pragma once

// Adapters for the gateway's ports, used by the demo and the tests.

#include "gateway.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace meters {

// [snippet:credentials]
// Holds every device's token. The gateway sees it only as a
// TokenVerifier; adding devices is for the code that creates the store.
// `final`: no class may derive from this one. `override` on verify asks the
// compiler to check that it really replaces TokenVerifier::verify.
class CredentialStore final : public TokenVerifier {
public:
    // Registers a device, or replaces its token if the ID is already known
    // (insert_or_assign). Both parameters are taken by value and moved into
    // the map; a Secret cannot be copied, so the caller must pass a
    // temporary or std::move one in.
    void add(std::string device_id, Secret token) {
        tokens_.insert_or_assign(std::move(device_id), std::move(token));
    }

    // True only if the device is known and the presented token has the same
    // bytes. find gives an iterator to the matching entry, or end() if none.
    [[nodiscard]] bool verify(std::string_view device_id,
                              const Secret& presented) const noexcept override {
        const auto found = tokens_.find(device_id);
        // An unknown device and a wrong token give the same answer, so a
        // caller cannot use the gateway to discover which IDs exist.
        // && stops early: equals runs only when the device was found.
        // found->second is the Secret stored for that device.
        return found != tokens_.end() && found->second.equals(presented);
    }

private:
    // Device ID to token. std::less<> (a "transparent" comparison) lets
    // find take the string_view directly, without building a std::string.
    std::map<std::string, Secret, std::less<>> tokens_;
};
// [/snippet:credentials]

// Keeps appended readings in memory; can be switched off to act like a
// store that cannot be reached.
class MemorySink final : public ReadingSink {
public:
    void append(std::string_view device_id, std::span<const Reading> readings) override {
        if (!available) throw StorageUnavailable("reading store unreachable");
        // All or nothing: anything that can throw happens before the
        // first reading is kept. With the room reserved, the moves below
        // cannot throw.
        std::vector<std::pair<std::string, Reading>> batch;
        batch.reserve(readings.size());
        for (const Reading& r : readings) batch.emplace_back(std::string(device_id), r);
        stored.reserve(stored.size() + batch.size());
        std::move(batch.begin(), batch.end(), std::back_inserter(stored));
    }

    bool available = true;
    std::vector<std::pair<std::string, Reading>> stored;
};

// [snippet:audit]
// Writes one line per event. The detail may come from a device, so it
// is escaped; an empty detail is written as "-".
// audit_value returns raw unchanged if every character is visible ASCII
// other than a quote or backslash. Otherwise it writes each other byte
// (a space, a newline, a non-ASCII byte, a quote, a backslash) as \xHH, two
// hex digits, and puts the whole value in quotes: the three characters
// a, newline, b come out as "a\x0ab". A newline from a device therefore
// cannot start a fake log line.
[[nodiscard]] std::string audit_value(std::string_view raw);

// An AuditLog that writes lines such as `audit event=rejected
// detail=truncated` to a stream it does not own (std::cout in the demo).
class StreamAudit final : public AuditLog {
public:
    explicit StreamAudit(std::ostream& out) noexcept : out_(out) {}
    // noexcept, as the port demands: if writing fails, the event is lost
    // rather than an exception escaping (see adapters.cpp).
    void record(std::string_view event, std::string_view detail) noexcept override;

private:
    std::ostream& out_;  // the stream must outlive this object
};
// [/snippet:audit]

}  // namespace meters
