#include "gateway.hpp"

namespace meters {

// [snippet:receive]
// Handles one upload: parse, then authenticate, then store, stopping at the
// first step that fails. The whole body sits in a try block, and the catch
// blocks turn any exception into a try_later reply, so nothing can escape
// this noexcept function (an exception escaping noexcept would end the
// program with std::terminate).
Reply Gateway::receive(std::span<const std::byte> bytes) noexcept {
    try {
        ParseResult parsed = parse_packet(bytes, limits_);
        // std::get_if<ParseError>(&parsed) gives a pointer to the error if
        // the variant holds one, or nullptr if it holds a Packet. Declaring
        // it inside the if makes the test "did parsing fail?".
        if (const ParseError* error = std::get_if<ParseError>(&parsed)) {
            audit_.record("rejected", error_name(*error));  // details for operators
            return {ReplyCode::malformed};  // builds a Reply; readings stays 0
        }
        // Here the variant must hold a Packet, so std::get cannot throw. A
        // const reference looks at the Packet inside `parsed`, without a copy.
        const Packet& packet = std::get<Packet>(parsed);

        if (!verifier_.verify(packet.device_id, packet.token)) {
            audit_.record("unauthorized", packet.device_id);  // the ID, never the token
            return {ReplyCode::unauthorized};
        }

        // Only now does anything the device sent reach the system.
        // The vector converts to the span append takes, and the string to a
        // string_view, with no copying. append may throw StorageUnavailable,
        // or any other exception; the catch blocks below handle both.
        sink_.append(packet.device_id, packet.readings);
        return {ReplyCode::accepted, packet.readings.size()};
    } catch (const StorageUnavailable&) {  // the failure the design expects
        audit_.record("storage_unavailable", "");
        return {ReplyCode::try_later};
    } catch (...) {  // `...` catches every other exception, whatever its type
        // Fail closed: an error nobody planned for is not a reason to
        // let a packet through, or to tell the device what went wrong.
        audit_.record("internal_error", "");
        return {ReplyCode::try_later};
    }
}
// [/snippet:receive]

std::string_view reply_name(ReplyCode code) noexcept {
    switch (code) {
        case ReplyCode::accepted: return "accepted";
        case ReplyCode::malformed: return "malformed";
        case ReplyCode::unauthorized: return "unauthorized";
        case ReplyCode::try_later: return "try_later";
    }
    return "unknown";
}

}  // namespace meters
