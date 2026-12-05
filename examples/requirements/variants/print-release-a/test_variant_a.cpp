// Answer A to Q7: a quota per person.
#include <stdexcept>
#include <vector>

#include "jobs.hpp"
#include "lld_test.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace variant_a;

namespace {

class RecordingPrintServer : public PrintServer {
public:
    void print(const PrinterId&, const PrintJob& job) override { printed.push_back(job.id); }
    std::vector<int> printed;
};

struct Office {
    HeldJobs held;
    Quotas quotas{500};
    RecordingPrintServer server;
    ReleaseStation station{"2-East", held, quotas, server};
};

}  // namespace

// [snippet:tests]
LLD_TEST(one_users_printing_does_not_use_anothers_pages) {
    Office office;
    static_cast<void>(office.held.hold("robin", "a.pdf", 500));
    const int kims = office.held.hold("kim", "b.pdf", 200);
    static_cast<void>(office.station.release("robin"));
    static_cast<void>(office.station.release("kim"));
    LLD_CHECK_EQ(office.quotas.account_for("robin").remaining(), 0);
    LLD_CHECK_EQ(office.quotas.account_for("kim").remaining(), 300);
    LLD_CHECK(office.server.printed.back() == kims);
}

LLD_TEST(the_report_writer_prints_1500_pages_after_facilities_sets_2000) {
    Office office;
    office.quotas.account_for("robin").set_monthly_pages(2000);
    const int report = office.held.hold("robin", "report.pdf", 1500);
    const std::vector<JobResult> results = office.station.release("robin");
    LLD_CHECK(results.at(0).outcome == JobOutcome::printed);
    LLD_CHECK(office.server.printed == std::vector<int>{report});
    LLD_CHECK_EQ(office.quotas.account_for("robin").remaining(), 500);
}

LLD_TEST(without_the_raise_the_report_is_refused_and_stays_held) {
    Office office;
    static_cast<void>(office.held.hold("robin", "report.pdf", 1500));
    const std::vector<JobResult> results = office.station.release("robin");
    LLD_CHECK(results.at(0).outcome == JobOutcome::over_quota);
    LLD_CHECK_EQ(office.held.count(), 1);
    LLD_CHECK_EQ(office.quotas.account_for("robin").remaining(), 500);
}

LLD_TEST(lowering_a_quota_below_what_was_used_leaves_nothing_not_a_negative) {
    QuotaAccount account{500};
    LLD_CHECK(account.try_charge(300));
    account.set_monthly_pages(200);
    LLD_CHECK_EQ(account.remaining(), 0);
    LLD_CHECK(!account.try_charge(1));
}

LLD_TEST(a_negative_quota_is_rejected) {
    QuotaAccount account{500};
    LLD_CHECK_THROWS(account.set_monthly_pages(-1), std::invalid_argument);
    LLD_CHECK_EQ(account.remaining(), 500);
}
// [/snippet:tests]
