#pragma once

#include "warehouse.hpp"

#include <stdexcept>
#include <string>
#include <vector>

// Test doubles for the audit store.
class RecordingAudit : public inv::AuditSink {
public:
    void record(const std::string& entry) override { entries.push_back(entry); }
    std::vector<std::string> entries;
};

class FailingAudit : public inv::AuditSink {
public:
    void record(const std::string&) override { throw std::runtime_error("audit store unavailable"); }
};
