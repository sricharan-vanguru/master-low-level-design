#include "fake_provider.hpp"

namespace pay {

FakeProvider::FakeProvider(long long decline_above_cents) : decline_above_(decline_above_cents) {}

// Replaces the remaining faults with the new list, in the same order.
void FakeProvider::script(std::initializer_list<Fault> faults) {
    faults_.assign(faults.begin(), faults.end());
}

// An account that was never charged has no entry in taken_, so the count
// is 0; otherwise it is the number of amounts stored for that account.
int FakeProvider::charges_to(std::string_view account) const {
    const auto found = taken_.find(account);
    return found == taken_.end() ? 0 : static_cast<int>(found->second.size());
}

// [snippet:provider-charge]
// The provider's side of one call, in four stages:
//   1. take this call's scripted fault, if any, and fail at once if it is
//      "unavailable" (nothing is done or recorded);
//   2. with a key, look for a record: the same request gets the stored
//      receipt again, a different request is refused with KeyReused;
//   3. otherwise do the work: make a new receipt, take the money if it is
//      not declined, and record the receipt under the key;
//   4. reply, unless the fault is "lose_response", which throws after the
//      work is done.
// Throws TransientFailure for either fault and KeyReused for a reused key.
Receipt FakeProvider::charge(const ChargeRequest& request) {
    ++calls_;  // counted first, so failed and repeated calls are counted too
    Fault fault = Fault::none;
    if (!faults_.empty()) {
        // Use up the next scripted fault: each call takes exactly one.
        fault = faults_.front();
        faults_.pop_front();
    }
    if (fault == Fault::unavailable) {
        throw TransientFailure("provider unavailable");  // before any work
    }

    // An empty key means "no idempotency": the call is always treated as new.
    const bool keyed = !request.idempotency_key.empty();
    if (keyed) {
        // find returns an iterator to the record, or end() if there is none.
        // found->second is the Stored value (found->first would be the key).
        const auto found = by_key_.find(request.idempotency_key);
        if (found != by_key_.end()) {
            // != uses the defaulted ==: any field differing means a
            // different request under an old key.
            if (found->second.request != request) {
                throw KeyReused("idempotency key already used for a different request");
            }
            // The stored receipt is answered again, a decline as much as a
            // charge. A lose_response fault still loses this reply.
            return reply(found->second.receipt, fault);  // a repeat: no money moves
        }
    }

    // A new charge. next_id_++ uses the current number, then adds one, so
    // the ids run "ch-1", "ch-2", ... in call order. An amount exactly at
    // the limit is still charged; only one above it is declined.
    Receipt receipt{"ch-" + std::to_string(next_id_++),
                    request.amount_cents > decline_above_ ? Outcome::declined : Outcome::charged};
    if (receipt.outcome == Outcome::charged) {
        // [] creates an empty list for an account seen for the first time.
        taken_[request.account].push_back(request.amount_cents);
    }
    if (keyed) {
        // A real provider stores this record in the same transaction as
        // the charge, so a crash cannot keep one without the other.
        // The record holds copies of the request and the receipt.
        by_key_.emplace(request.idempotency_key, Stored{request, receipt});
    }
    return reply(receipt, fault);
}

// The last step of every successful-so-far call. With lose_response, the
// money (if any) has moved and the record exists, but the caller gets an
// exception instead of the receipt: exactly the "did it happen?" case.
Receipt FakeProvider::reply(Receipt receipt, Fault fault) const {
    if (fault == Fault::lose_response) {
        throw TransientFailure("timed out waiting for the reply");
    }
    return receipt;
}
// [/snippet:provider-charge]

}  // namespace pay
