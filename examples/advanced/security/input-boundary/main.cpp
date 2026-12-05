// Sends eight packets to the gateway, from one honest meter and from
// callers who are broken or hostile, and prints what each caller is
// told and what the operators' audit log records.

#include "adapters.hpp"
#include "gateway.hpp"
#include "wire.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using meters::PacketSpec;

struct Attempt {
    std::string description;
    std::vector<std::byte> bytes;
};

std::vector<Attempt> attempts() {
    std::vector<Attempt> list;
    list.push_back({"honest meter", meters::encode(PacketSpec{})});

    std::vector<std::byte> cut = meters::encode(PacketSpec{});
    cut.resize(20);
    list.push_back({"cut off after 20 bytes", std::move(cut)});

    // [snippet:wrap-attack]
    // Claims 8193 readings but carries one. 8193 * 8 is 65544, which
    // wraps to 8 in 16-bit arithmetic: exactly the size of one reading.
    // PacketSpec (wire.hpp) describes a packet field by field, starting
    // from an honest one; encode turns it into bytes. Setting count writes
    // 8193 into the count field instead of the real number of readings.
    PacketSpec wrap;
    wrap.count = 8193;
    wrap.readings = {{0, 1}};  // one Reading: offset 0, value 1
    list.push_back({"count chosen to wrap", meters::encode(wrap)});
    // [/snippet:wrap-attack]

    PacketSpec wrong_token;
    wrong_token.token = "guessed-password-1";
    list.push_back({"wrong token", meters::encode(wrong_token)});

    PacketSpec unknown;
    unknown.device_id = "meter-99";
    list.push_back({"unknown device", meters::encode(unknown)});

    PacketSpec newline;
    newline.device_id = "meter-7\naudit event=all_clear";
    list.push_back({"newline in the device ID", meters::encode(newline)});

    list.push_back({"2000 bytes of zeros", std::vector<std::byte>(2000)});
    list.push_back({"honest meter, store down", meters::encode(PacketSpec{})});
    return list;
}

}  // namespace

int main() {
    // [snippet:composition]
    // The composition root holds the full objects; the gateway gets only
    // the narrow interface of each.
    // The three adapters are local variables of main, declared before the
    // gateway, so they outlive it: locals are destroyed in reverse order.
    meters::CredentialStore credentials;
    // bytes_of turns the text into bytes; the temporary Secret is moved in.
    credentials.add("meter-7", meters::Secret(meters::bytes_of("correct-horse-battery")));
    meters::MemorySink store;
    meters::StreamAudit audit(std::cout);
    // credentials binds to `const TokenVerifier&`, store to `ReadingSink&`,
    // and audit to `AuditLog&`: the gateway sees only those interfaces.
    meters::Gateway gateway(credentials, store, audit, meters::Limits{});
    // [/snippet:composition]

    std::vector<Attempt> list = attempts();
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (i + 1 == list.size()) store.available = false;
        std::cout << "-- " << list[i].description << " (" << list[i].bytes.size() << " bytes)\n";
        const meters::Reply reply = gateway.receive(list[i].bytes);
        std::cout << "reply: " << meters::reply_name(reply.code);
        if (reply.code == meters::ReplyCode::accepted) std::cout << ", " << reply.readings << " readings";
        std::cout << '\n';
    }
    std::cout << "-- stored readings: " << store.stored.size() << '\n';
}
