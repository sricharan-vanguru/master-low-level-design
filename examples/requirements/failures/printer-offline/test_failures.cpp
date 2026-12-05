#include <deque>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "jobs.hpp"
#include "lld_test.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace print_release;

namespace {

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) records one if
// the two differ (and prints both), and LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type. A failed check does not
// stop the test. All four come from the site's test header, lld_test.hpp.

// A fake badge system: B-01 is robin's badge, and setting reachable to
// false makes every lookup throw, like a badge system that timed out.
class FakeBadges : public BadgeDirectory {
public:
    std::map<BadgeId, UserId> owners{{"B-01", "robin"}};
    bool reachable = true;
    std::optional<UserId> owner_of(const BadgeId& badge) const override {
        if (!reachable) throw BadgeSystemUnavailable("timed out");
        const auto found = owners.find(badge);
        if (found == owners.end()) return std::nullopt;
        return found->second;
    }
};

// Follows a script of reports, one per job; with no script left, every job
// completes. Records each page that comes out, as (job ID, page number).
// A test sets `script` to the reports it wants, for example
// {{PrintStatus::jammed, 4}} for "the next job jams after 4 pages".
// std::deque is used because reports are taken off the front.
class ScriptedPrintServer : public PrintServer {
public:
    std::deque<PrintReport> script;
    bool reachable = true;  // false: every print throws PrintServerUnavailable
    std::vector<std::pair<int, int>> pages_out;

    // The PrinterId parameter has no name because this fake does not use it.
    PrintReport print(const PrinterId&, const PrintJob& job) override {
        if (!reachable) throw PrintServerUnavailable("no connection");
        // By default the job completes; a scripted report replaces that,
        // and is used up (pop_front) so the next job gets the next report.
        PrintReport report{PrintStatus::completed, job.pages};
        if (!script.empty()) {
            report = script.front();
            script.pop_front();
        }
        // Record each page that came out, numbered from the job's first page.
        for (int i = 0; i < report.pages_printed; ++i) {
            pages_out.emplace_back(job.id, job.first_page + i);
        }
        return report;
    }

    // I-2: no page of any job came out twice.
    // A std::set keeps only one copy of each (job, page) pair. If building
    // a set from the recorded pages loses nothing, no pair was repeated.
    [[nodiscard]] bool no_page_twice() const {
        const std::set<std::pair<int, int>> unique(pages_out.begin(), pages_out.end());
        return unique.size() == pages_out.size();
    }
};

struct Office {
    FakeBadges badges;
    ScriptedPrintServer server;
    HeldJobs held;
    Quotas quotas{500};
    ReleaseStation station{"2-East", badges, held, quotas, server};

    Office() = default;
    // `station` refers to the other members; a copy would refer to the
    // original's members.
    Office(const Office&) = delete;
    Office& operator=(const Office&) = delete;

    // Pages charged to the user so far: the 500 allowance minus what is
    // left. (No test here grants extra pages, so this is exact.)
    [[nodiscard]] int used(const UserId& user) { return 500 - quotas.account_for(user).remaining(); }
};

const Minutes ten{std::chrono::hours{10}};

}  // namespace

// F-1 The badge system does not answer: nothing prints, nothing is charged,
// and the panel says to try again later.
// Switches the badge system off, then checks that release reports it,
// sends no page, charges nothing, and leaves the job held.
LLD_TEST(f1_badge_system_down_prints_nothing_and_changes_nothing) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.badges.reachable = false;

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.outcome == ReleaseOutcome::badge_system_unavailable);
    LLD_CHECK(office.server.pages_out.empty());
    LLD_CHECK_EQ(office.used("robin"), 0);
    LLD_CHECK_EQ(office.held.count(), 1);
}

// F-2 The printer jams after 4 of 10 pages: 4 pages are charged, and pages
// 5 to 10 stay held.
// One 10-page job, scripted to jam after 4. The result says interrupted
// with 4 pages, 4 are charged (10 charged, 6 refunded), and the held job
// now starts at page 5 with 6 pages left. at(0) is like [0] but throws if
// the vector is empty, so a missing result fails loudly. std::size_t{1}
// matches the unsigned type that size() returns.
LLD_TEST(f2_a_jam_keeps_the_unprinted_pages_and_charges_only_printed_ones) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.script = {{PrintStatus::jammed, 4}};

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.jobs.at(0).outcome == JobOutcome::interrupted);
    LLD_CHECK_EQ(result.jobs.at(0).pages_printed, 4);
    LLD_CHECK_EQ(office.used("robin"), 4);
    const std::vector<PrintJob> left = office.held.jobs_for("robin");
    LLD_CHECK_EQ(left.size(), std::size_t{1});
    LLD_CHECK_EQ(left.at(0).first_page, 5);
    LLD_CHECK_EQ(left.at(0).pages, 6);
}

// F-2 After a jam, releasing again prints the rest, and no page twice.
// The first release jams after 4 pages; `(void)` discards its result,
// like static_cast<void>. The script is now empty, so the second release
// completes pages 5 to 10: 10 pages out in total, none twice, 10 charged,
// and nothing left held.
LLD_TEST(f2_after_a_jam_the_rest_prints_without_repeating_a_page) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.script = {{PrintStatus::jammed, 4}};
    (void)office.station.release("B-01");

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.jobs.at(0).outcome == JobOutcome::printed);
    LLD_CHECK_EQ(office.server.pages_out.size(), std::size_t{10});
    LLD_CHECK(office.server.no_page_twice());
    LLD_CHECK_EQ(office.used("robin"), 10);  // I-3: charged = printed
    LLD_CHECK_EQ(office.held.count(), 0);
}

// F-2 Jobs after the one that jammed are not sent and not charged.
// Two jobs; the first jams after 4 pages. The second is marked
// not_attempted and never charged, so only 4 pages are used, and both jobs
// (the rest of the first, and all of the second) are still held.
LLD_TEST(f2_jobs_after_a_jam_are_not_attempted_or_charged) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.held.hold("robin", "notes.txt", 2, ten);
    office.server.script = {{PrintStatus::jammed, 4}};

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.jobs.at(1).outcome == JobOutcome::not_attempted);
    LLD_CHECK_EQ(office.used("robin"), 4);
    LLD_CHECK_EQ(office.held.count(), 2);
    LLD_CHECK_EQ(panel_text(result),
                 std::string("Printer problem: 2 job(s) still held; try another printer."));
}

// F-3 The printer is offline before the first page: nothing is charged, and
// the whole job stays held.
// Offline with 0 pages printed: keep_unprinted(id, 0) changes nothing,
// and the whole charge of 10 is refunded. The job still starts at page 1.
LLD_TEST(f3_offline_before_the_first_page_refunds_everything) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.script = {{PrintStatus::offline, 0}};

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.jobs.at(0).outcome == JobOutcome::interrupted);
    LLD_CHECK_EQ(office.used("robin"), 0);
    const std::vector<PrintJob> left = office.held.jobs_for("robin");
    LLD_CHECK_EQ(left.at(0).first_page, 1);
}

// F-4 The print server cannot be reached: nothing is charged, and the job
// stays held.
// The print server throws PrintServerUnavailable. print_one catches it,
// refunds the charge, and does not touch the held job.
LLD_TEST(f4_print_server_unreachable_refunds_and_keeps_the_job) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.reachable = false;

    const ReleaseResult result = office.station.release("B-01");

    LLD_CHECK(result.jobs.at(0).outcome == JobOutcome::not_sent);
    LLD_CHECK_EQ(office.used("robin"), 0);
    LLD_CHECK_EQ(office.held.count(), 1);
}

// I-6 What is left of an interrupted job is still deleted 24 hours after the
// job was first submitted, not 24 hours after the jam.
// The job was submitted at 10:00. keep_unprinted never changes
// submitted_at, so exactly 24 hours after 10:00 the rest of it expires.
LLD_TEST(i6_the_rest_of_a_job_expires_from_its_first_submission) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.script = {{PrintStatus::jammed, 4}};
    (void)office.station.release("B-01");  // the jam is at 10:00

    LLD_CHECK_EQ(office.held.expire(ten + HeldJobs::hold_limit), 1);
}

// F-7 A report that claims all pages printed but says "jammed" breaks the
// print server's contract. It is rejected before the job changes.
// Uses HeldJobs on its own, with no station. 10 of 10 pages (that would
// leave no pages) and -1 pages are both refused, and the job still has all
// 10 pages afterwards, so the failed calls changed nothing.
LLD_TEST(f7_an_impossible_report_is_rejected_before_the_job_changes) {
    HeldJobs held;
    const int id = held.hold("robin", "report.pdf", 10, ten);

    LLD_CHECK_THROWS(held.keep_unprinted(id, 10), std::logic_error);
    LLD_CHECK_THROWS(held.keep_unprinted(id, -1), std::logic_error);
    const std::vector<PrintJob> left = held.jobs_for("robin");
    LLD_CHECK_EQ(left.at(0).pages, 10);
}

// F-7 through the station: the impossible report throws out of release, the
// job keeps all its pages, and its full charge stays (the refund never runs).
// The script says "jammed, 10 pages printed" for a 10-page job. The
// logic_error from keep_unprinted escapes from release, which
// LLD_CHECK_THROWS expects. The charge of 10 stays (the refund line never
// ran), and the job is unchanged.
LLD_TEST(f7_an_impossible_report_through_the_station_keeps_the_full_charge) {
    Office office;
    office.held.hold("robin", "report.pdf", 10, ten);
    office.server.script = {{PrintStatus::jammed, 10}};

    LLD_CHECK_THROWS(office.station.release("B-01"), std::logic_error);

    LLD_CHECK_EQ(office.used("robin"), 10);
    const std::vector<PrintJob> left = office.held.jobs_for("robin");
    LLD_CHECK_EQ(left.at(0).first_page, 1);
    LLD_CHECK_EQ(left.at(0).pages, 10);
}

// I-4 A refund can never make the used pages negative.
// 3 pages charged, then a refund of 4 is refused with std::logic_error,
// and 500 - 3 = 497 pages are still left: the failed refund changed nothing.
LLD_TEST(i4_a_refund_larger_than_the_pages_used_is_rejected) {
    QuotaAccount account(500);
    LLD_CHECK(account.try_charge(3));
    LLD_CHECK_THROWS(account.refund(4), std::logic_error);
    LLD_CHECK_EQ(account.remaining(), 497);
}

// I-4 A negative grant, which could push the used pages over the limit, is
// rejected.
// All 500 pages used; a grant of -1 would leave -1 pages. It is refused,
// and 0 pages are still left.
LLD_TEST(i4_a_negative_grant_is_rejected) {
    QuotaAccount account(500);
    LLD_CHECK(account.try_charge(500));
    LLD_CHECK_THROWS(account.grant_extra(-1), std::invalid_argument);
    LLD_CHECK_EQ(account.remaining(), 0);
}
// [/snippet:tests]
