#pragma once

// The trust boundary: bytes from devices on the internet come in here,
// and only checked, authenticated packets go further.

#include "packet.hpp"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <string_view>

namespace meters {

// [snippet:ports]
// Each port grants the gateway one narrow power, and nothing more.
// A port is an abstract class: `virtual ... = 0` declares a function with
// no body here, which a concrete class (an adapter) must provide. The
// gateway calls through the port and never knows which adapter it has.
// The virtual destructor makes destroying an adapter through a port safe.

// Can check a device's credential. Cannot list devices, read a stored
// token, or add a device. verify is const (checking changes nothing) and
// noexcept (it reports a failure as false, never by throwing).
class TokenVerifier {
public:
    virtual ~TokenVerifier() = default;
    [[nodiscard]] virtual bool verify(std::string_view device_id,
                                      const Secret& presented) const noexcept = 0;
};

// The one exception the gateway expects from storage. Its own type, so
// the gateway can catch it apart from every other error.
class StorageUnavailable : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;  // reuse runtime_error's constructors
};

// Can add readings for a device. Cannot read, change, or delete any.
// Stores all of the readings or none: if append throws, nothing was
// stored. Throws StorageUnavailable if the store cannot be reached.
// The readings arrive as a span: a view of the caller's vector, not a copy.
class ReadingSink {
public:
    virtual ~ReadingSink() = default;
    virtual void append(std::string_view device_id, std::span<const Reading> readings) = 0;
};

// Records security-relevant events for the operators. Must not throw.
class AuditLog {
public:
    virtual ~AuditLog() = default;
    virtual void record(std::string_view event, std::string_view detail) noexcept = 0;
};
// [/snippet:ports]

// [snippet:gateway]
// What a device is told. Deliberately vague: "unauthorized" does not
// say whether the device ID or the token was wrong, and "malformed"
// does not say which check failed. The audit log has the details.
enum class ReplyCode { accepted, malformed, unauthorized, try_later };

// The whole answer to a device. The default code is try_later, so a Reply
// that is not filled in properly still refuses rather than accepts.
struct Reply {
    ReplyCode code = ReplyCode::try_later;
    std::size_t readings = 0;  // how many were stored, if accepted
};

[[nodiscard]] std::string_view reply_name(ReplyCode code) noexcept;

// The trust boundary itself. It holds references to the three ports, so
// it owns none of them: whoever builds the gateway owns the adapters.
class Gateway {
public:
    // The ports must outlive the gateway.
    Gateway(const TokenVerifier& verifier, ReadingSink& sink, AuditLog& audit,
            Limits limits) noexcept
        : verifier_(verifier), sink_(sink), audit_(audit), limits_(limits) {}

    // Never throws, and never accepts by mistake: any failure it did not
    // expect becomes try_later, with nothing stored.
    [[nodiscard]] Reply receive(std::span<const std::byte> bytes) noexcept;

private:
    // References, not copies: each names an object that lives elsewhere.
    // verifier_ is a reference to const, so the gateway can only call verify.
    const TokenVerifier& verifier_;
    ReadingSink& sink_;
    AuditLog& audit_;
    Limits limits_;  // a copy: small, and fixed for the gateway's life
};
// [/snippet:gateway]

}  // namespace meters
