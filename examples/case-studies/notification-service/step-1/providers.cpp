#include "providers.hpp"

namespace acme_mail {

int Client::submit(const Envelope& envelope) {
    if (!failures_.empty()) {
        const Failure failure = failures_.front();
        failures_.pop_front();
        if (failure.delivered_anyway) deliver(envelope);
        return failure.status;
    }
    deliver(envelope);
    return 202;
}

void Client::fail_next(int status, bool delivered_anyway) {
    failures_.push_back({status, delivered_anyway});
}

void Client::deliver(const Envelope& envelope) {
    // A key seen before means this is a repeat: accept it, send nothing.
    if (!envelope.dedupe_key.empty() && !seen_keys_.insert(envelope.dedupe_key).second) return;
    delivered_.push_back(envelope);
}

}  // namespace acme_mail

namespace textly {

void Gateway::send_text(const std::string& number, const std::string& body) {
    if (!failures_.empty()) {
        const Failure failure = failures_.front();
        failures_.pop_front();
        if (failure.delivered_anyway) delivered_.push_back({number, body});
        throw Error(failure.what, failure.retryable);
    }
    delivered_.push_back({number, body});
}

void Gateway::fail_next(const std::string& what, bool retryable, bool delivered_anyway) {
    failures_.push_back({what, retryable, delivered_anyway});
}

}  // namespace textly

namespace pushy {

Result Api::push(std::string_view device, std::string_view title, std::string_view body) {
    if (!failures_.empty()) {
        const Result result = failures_.front();
        failures_.pop_front();
        return result;
    }
    delivered_.push_back({std::string(device), std::string(title), std::string(body)});
    return Result::ok;
}

void Api::fail_next(Result result) { failures_.push_back(result); }

}  // namespace pushy
