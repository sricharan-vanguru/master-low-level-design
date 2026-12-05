#include "adapters.hpp"
#include "gateway.hpp"
#include "wire.hpp"

#include <lld_test.hpp>

#include <new>
#include <sstream>
#include <string>
#include <vector>

using meters::encode;
using meters::Gateway;
using meters::PacketSpec;
using meters::ReplyCode;

namespace meters {
std::ostream& operator<<(std::ostream& out, ReplyCode code) { return out << reply_name(code); }
}  // namespace meters

namespace {

// A verifier that counts how often it is asked.
class CountingVerifier final : public meters::TokenVerifier {
public:
    explicit CountingVerifier(const meters::TokenVerifier& real) noexcept : real_(real) {}
    bool verify(std::string_view id, const meters::Secret& presented) const noexcept override {
        ++calls;
        return real_.verify(id, presented);
    }
    mutable int calls = 0;

private:
    const meters::TokenVerifier& real_;
};

class ThrowingSink final : public meters::ReadingSink {
public:
    void append(std::string_view, std::span<const meters::Reading>) override { throw std::bad_alloc(); }
};

struct Fixture {
    Fixture() {
        credentials.add("meter-7", meters::Secret(meters::bytes_of("correct-horse-battery")));
    }
    meters::CredentialStore credentials;
    CountingVerifier verifier{credentials};
    meters::MemorySink store;
    std::ostringstream audit_text;
    meters::StreamAudit audit{audit_text};
    Gateway gateway{verifier, store, audit, meters::Limits{}};
};

}  // namespace

// [snippet:gateway-tests]
// LLD_TEST(name) defines one test; LLD_CHECK(condition) and
// LLD_CHECK_EQ(actual, expected) record a failure if the condition is false
// or the values differ (both come from lld_test.hpp).
// Each test starts with `Fixture f;`, defined above these tests: a fresh
// gateway wired to a CredentialStore that knows meter-7, a MemorySink, and
// an audit log written to a string (f.audit_text), so a test can read
// exactly what was logged. The verifier is wrapped in a CountingVerifier,
// which counts its calls in f.verifier.calls and then asks the real store.

// The honest path: three readings stored, and nothing in the audit log.
LLD_TEST(an_honest_packet_is_stored) {
    Fixture f;
    const meters::Reply reply = f.gateway.receive(encode(PacketSpec{}));
    LLD_CHECK_EQ(reply.code, ReplyCode::accepted);
    LLD_CHECK_EQ(reply.readings, std::size_t{3});
    LLD_CHECK_EQ(f.store.stored.size(), std::size_t{3});
    LLD_CHECK_EQ(f.audit_text.str(), "");
}

// Both get `unauthorized`; only the audit log, for operators, records
// which device ID was involved. Neither stores anything.
LLD_TEST(a_wrong_token_and_an_unknown_device_look_the_same_to_the_caller) {
    Fixture f;
    PacketSpec wrong_token;
    wrong_token.token = "guessed-password-1";
    PacketSpec unknown;
    unknown.device_id = "meter-99";
    LLD_CHECK_EQ(f.gateway.receive(encode(wrong_token)).code, ReplyCode::unauthorized);
    LLD_CHECK_EQ(f.gateway.receive(encode(unknown)).code, ReplyCode::unauthorized);
    LLD_CHECK(f.store.stored.empty());
    LLD_CHECK_EQ(f.audit_text.str(),
                 "audit event=unauthorized detail=meter-7\n"
                 "audit event=unauthorized detail=meter-99\n");
}

// Version 9 is refused by the parser, so the verifier is never called
// (calls stays 0): nothing is authenticated before it is understood.
LLD_TEST(a_malformed_packet_never_reaches_the_verifier_or_the_store) {
    Fixture f;
    PacketSpec bad;
    bad.version = 9;
    LLD_CHECK_EQ(f.gateway.receive(encode(bad)).code, ReplyCode::malformed);
    LLD_CHECK_EQ(f.verifier.calls, 0);
    LLD_CHECK(f.store.stored.empty());
    LLD_CHECK_EQ(f.audit_text.str(), "audit event=rejected detail=unsupported_version\n");
}

// Two kinds of storage failure, both answered with try_later. First the
// expected one: the store is switched off, so append throws
// StorageUnavailable. Then an unexpected one: ThrowingSink, defined above,
// throws std::bad_alloc from append, which only the catch (...) handles.
LLD_TEST(any_failure_while_storing_fails_closed) {
    Fixture f;
    f.store.available = false;
    LLD_CHECK_EQ(f.gateway.receive(encode(PacketSpec{})).code, ReplyCode::try_later);
    LLD_CHECK(f.store.stored.empty());

    // A second gateway, sharing the fixture's credentials and audit log.
    ThrowingSink broken;
    Gateway gateway(f.credentials, broken, f.audit, meters::Limits{});
    LLD_CHECK_EQ(gateway.receive(encode(PacketSpec{})).code, ReplyCode::try_later);
    LLD_CHECK_EQ(f.audit_text.str(),
                 "audit event=storage_unavailable detail=-\n"
                 "audit event=internal_error detail=-\n");
}

// Sends a wrong token, then the same token in a malformed packet, and
// searches the whole audit text for part of it. receive is [[nodiscard]],
// so static_cast<void>(...) marks its reply as ignored on purpose.
LLD_TEST(the_token_never_appears_in_the_audit_log) {
    Fixture f;
    PacketSpec spec;
    spec.token = "guessed-password-1";
    static_cast<void>(f.gateway.receive(encode(spec)));
    spec.version = 7;
    static_cast<void>(f.gateway.receive(encode(spec)));
    // find returns std::string::npos when the text is not there at all.
    LLD_CHECK(f.audit_text.str().find("guessed") == std::string::npos);
}
// [/snippet:gateway-tests]

LLD_TEST(audit_values_from_devices_are_escaped) {
    LLD_CHECK_EQ(meters::audit_value("meter-7"), "meter-7");
    LLD_CHECK_EQ(meters::audit_value(""), "-");
    LLD_CHECK_EQ(meters::audit_value("a\nb c"), "\"a\\x0ab\\x20c\"");
    LLD_CHECK_EQ(meters::audit_value("say \"x\""), "\"say\\x20\\x22x\\x22\"");
}
