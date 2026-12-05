// One test per acceptance criterion, named after it (REQ-06). Each comment
// repeats the criterion the test checks.
#include <map>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "jobs.hpp"
#include "lld_test.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace print_release;
using std::chrono::hours;
using std::chrono::minutes;

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for `actual == expected` and prints both values when they differ; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. A failed check does not stop the test: the
// remaining checks still run. They come from the site's small test header,
// lld_test.hpp.

// A fake badge system: the test fills `owners` with the badges it wants.
// `override` asks the compiler to confirm this really replaces the virtual
// function in BadgeDirectory. find returns an iterator to the matching
// entry, or owners.end() if there is none; found->second is the user ID.
class FakeBadges : public BadgeDirectory {
public:
    std::map<BadgeId, UserId> owners;
    std::optional<UserId> owner_of(const BadgeId& badge) const override {
        const auto found = owners.find(badge);
        if (found == owners.end()) return std::nullopt;
        return found->second;
    }
};

// Records what would have been printed, instead of printing it. A test
// can then compare `printed` with the list it expects, in order.
// emplace_back builds the (printer, job ID) pair straight in the vector.
class RecordingPrintServer : public PrintServer {
public:
    std::vector<std::pair<PrinterId, int>> printed;  // printer, job ID
    void print(const PrinterId& printer, const PrintJob& job) override {
        printed.emplace_back(printer, job.id);
    }
};

// Everything one test needs, built fresh by `Office office;` in each test,
// so no test can see another's jobs or quotas.
// Members are built in order, so the station is built last and refers to
// the others; all are destroyed together at the end of each test.
struct Office {
    FakeBadges badges;
    RecordingPrintServer server;
    HeldJobs held;
    Quotas quotas{500};
    ReleaseStation station{"2-East", badges, held, quotas, server};

    Office() {
        badges.owners = {{"B-01", "robin"}, {"B-02", "kim"}};
    }
    // `station` refers to the other members, so a copy would refer to the
    // original's members.
    Office(const Office&) = delete;
    Office& operator=(const Office&) = delete;
    // Leaves `pages` of this month's quota for the user by charging the
    // rest of the 500: leave_quota("kim", 20) charges 480. The check fails
    // the test if that charge is refused.
    void leave_quota(const UserId& user, int pages) {
        LLD_CHECK(quotas.account_for(user).try_charge(500 - pages));
    }
};

const minutes nine = hours{9};

// AC-1.1 Given the print server reports a job, then it is held, nothing is
// printed, and it is listed for its owner only.
// Holds one job for robin, then proves the server printed nothing, robin's
// list has exactly that job, and kim's list is empty. `1u` is an unsigned
// 1, to match the unsigned type that size() returns.
LLD_TEST(ac_1_1_a_reported_job_is_held_not_printed) {
    Office office;
    const int id = office.held.hold("robin", "budget.xlsx", 12, nine);
    LLD_CHECK(office.server.printed.empty());
    const std::vector<PrintJob> robins = office.held.jobs_for("robin");
    LLD_CHECK_EQ(robins.size(), 1u);
    LLD_CHECK_EQ(robins.front().id, id);
    LLD_CHECK(office.held.jobs_for("kim").empty());
}

// AC-1.2 (protects assumption A8) A job with no pages is rejected.
// Tries to hold a 0-page job: hold must throw std::invalid_argument, and
// count() must still be 0, so the bad job was not stored.
LLD_TEST(ac_1_2_a_job_with_no_pages_is_rejected) {
    Office office;
    LLD_CHECK_THROWS(office.held.hold("robin", "empty.pdf", 0, nine), std::invalid_argument);
    LLD_CHECK_EQ(office.held.count(), 0);
}

// AC-2.1 Given a user with held jobs that fit their quota, when they badge
// in, then every job prints at this printer, oldest first, their quota
// goes down by the pages printed, and no job of theirs is still held.
// Robin holds a 12-page and then a 3-page job. Comparing the whole
// `printed` list proves both printed, at 2-East, in that order. 500 - 15 =
// 485 pages are left, and nothing of robin's is still held.
LLD_TEST(ac_2_1_badging_in_prints_all_held_jobs_oldest_first) {
    Office office;
    const int first = office.held.hold("robin", "budget.xlsx", 12, nine);
    const int second = office.held.hold("robin", "minutes.docx", 3, nine + minutes{5});
    const ReleaseResult result = office.station.release("B-01");
    LLD_CHECK(result.outcome == ReleaseOutcome::released);
    const std::vector<std::pair<PrinterId, int>> expected{{"2-East", first}, {"2-East", second}};
    LLD_CHECK(office.server.printed == expected);
    LLD_CHECK_EQ(office.quotas.account_for("robin").remaining(), 485);
    LLD_CHECK(office.held.jobs_for("robin").empty());
}

// AC-2.2 Given a badge the badge system does not know, when it is used,
// then nothing prints and the panel says "Badge not recognised."
// B-17 is not in the fake directory. The outcome and the panel text say
// so, nothing printed, and robin's job is still held (count is 1).
// hold's returned ID is not needed here, so it is simply not stored.
LLD_TEST(ac_2_2_an_unknown_badge_prints_nothing) {
    Office office;
    office.held.hold("robin", "budget.xlsx", 12, nine);
    const ReleaseResult result = office.station.release("B-17");
    LLD_CHECK(result.outcome == ReleaseOutcome::badge_not_recognised);
    LLD_CHECK_EQ(panel_text(result), std::string("Badge not recognised."));
    LLD_CHECK(office.server.printed.empty());
    LLD_CHECK_EQ(office.held.count(), 1);
}

// AC-2.3 Given a user with no held jobs, when they badge in, then the panel
// says "No jobs waiting."
// Robin's badge is known but nothing is held for robin.
LLD_TEST(ac_2_3_no_held_jobs_says_so) {
    Office office;
    const ReleaseResult result = office.station.release("B-01");
    LLD_CHECK(result.outcome == ReleaseOutcome::no_jobs_waiting);
    LLD_CHECK_EQ(panel_text(result), std::string("No jobs waiting."));
}

// AC-2.4 (assumption A5) Given a user with 20 pages of quota left, when they release a
// 30-page job, then it is not printed, it stays held, the quota is
// unchanged, and the panel says the quota is exceeded.
// Kim has 20 pages left and holds a 30-page job. The checks prove each
// part of the criterion: nothing printed, the job is still held, the
// quota is still 20 (try_charge changed nothing), the result names the job
// as over_quota, and the panel text gives the reason.
LLD_TEST(ac_2_4_a_job_over_quota_is_not_printed_and_stays_held) {
    Office office;
    office.leave_quota("kim", 20);
    const int id = office.held.hold("kim", "contract.pdf", 30, nine);
    const ReleaseResult result = office.station.release("B-02");
    LLD_CHECK(office.server.printed.empty());
    LLD_CHECK_EQ(office.held.jobs_for("kim").size(), 1u);
    LLD_CHECK_EQ(office.quotas.account_for("kim").remaining(), 20);
    LLD_CHECK_EQ(result.jobs.size(), 1u);
    LLD_CHECK_EQ(result.jobs.front().job_id, id);
    LLD_CHECK(result.jobs.front().outcome == JobOutcome::over_quota);
    LLD_CHECK_EQ(panel_text(result),
                 std::string("Printing 0 job(s). 1 job(s) not printed: quota exceeded."));
}

// AC-2.5 (Q22) Given 20 pages left and held jobs of 30 then 5 pages, when the
// user badges in, then the 5-page job prints and the 30-page job stays held.
// The 30-page job comes first and does not fit; the loop goes on, so the
// 5-page job still prints. Only `small` was printed, only `big` is still
// held, and 20 - 5 = 15 pages are left.
LLD_TEST(ac_2_5_each_job_is_judged_on_its_own) {
    Office office;
    office.leave_quota("kim", 20);
    const int big = office.held.hold("kim", "contract.pdf", 30, nine);
    const int small = office.held.hold("kim", "memo.docx", 5, nine + minutes{2});
    static_cast<void>(office.station.release("B-02"));
    const std::vector<std::pair<PrinterId, int>> expected{{"2-East", small}};
    LLD_CHECK(office.server.printed == expected);
    const std::vector<PrintJob> still_held = office.held.jobs_for("kim");
    LLD_CHECK_EQ(still_held.size(), 1u);
    LLD_CHECK_EQ(still_held.front().id, big);
    LLD_CHECK_EQ(office.quotas.account_for("kim").remaining(), 15);
}

// AC-2.6 Given two users with held jobs, when one badges in, then only that
// user's jobs print.
// Robin and kim both have a job held. After robin badges in, only robin's
// job printed and kim's is still held.
LLD_TEST(ac_2_6_only_the_badge_owners_jobs_print) {
    Office office;
    const int robins = office.held.hold("robin", "budget.xlsx", 12, nine);
    office.held.hold("kim", "contract.pdf", 30, nine);
    static_cast<void>(office.station.release("B-01"));
    const std::vector<std::pair<PrinterId, int>> expected{{"2-East", robins}};
    LLD_CHECK(office.server.printed == expected);
    LLD_CHECK_EQ(office.held.jobs_for("kim").size(), 1u);
}

// AC-2.7 (added by the traceability check for FR-2) Given a user's held
// job, when they badge in at a different printer from the one in the other
// tests, then it prints at that printer.
// A second station, 3-West, shares the office's badges, held jobs,
// quotas, and server. Badging in there prints robin's job at 3-West, which
// proves the station sends jobs to its own printer, not a fixed one.
LLD_TEST(ac_2_7_jobs_print_at_whichever_printer_the_user_badges_in_at) {
    Office office;
    const int job = office.held.hold("robin", "budget.xlsx", 12, nine);
    ReleaseStation west{"3-West", office.badges, office.held, office.quotas, office.server};
    static_cast<void>(west.release("B-01"));
    const std::vector<std::pair<PrinterId, int>> expected{{"3-West", job}};
    LLD_CHECK(office.server.printed == expected);
}

// AC-3.1 Given a job held for 24 hours or more, when the expiry check runs,
// then it is deleted and can no longer be released; a job held for less
// than 24 hours is kept.
// old.pdf was held at 09:00, new.pdf at 09:01. At 09:00 the next day,
// old.pdf has waited exactly 24 hours, so it goes (the boundary case), and
// new.pdf, one minute short, stays. Badging in then prints only one job.
LLD_TEST(ac_3_1_jobs_held_24_hours_are_deleted) {
    Office office;
    office.held.hold("robin", "old.pdf", 4, nine);
    office.held.hold("robin", "new.pdf", 2, nine + minutes{1});
    LLD_CHECK_EQ(office.held.expire(nine + hours{24}), 1);
    const std::vector<PrintJob> left = office.held.jobs_for("robin");
    LLD_CHECK_EQ(left.size(), 1u);
    LLD_CHECK_EQ(left.front().document, std::string("new.pdf"));
    static_cast<void>(office.station.release("B-01"));
    LLD_CHECK_EQ(office.server.printed.size(), 1u);
}

// AC-4.1 (assumption A5) Given a job refused for quota, when facilities grants enough extra
// pages and the user badges in again, then the job prints.
// Kim's 30-page job is refused with 20 pages left. 20 extra pages make
// 40, so the second badge-in prints it, leaving 40 - 30 = 10. The printed
// list has the job once: the first, refused attempt printed nothing.
LLD_TEST(ac_4_1_extra_pages_let_a_refused_job_print) {
    Office office;
    office.leave_quota("kim", 20);
    const int id = office.held.hold("kim", "contract.pdf", 30, nine);
    static_cast<void>(office.station.release("B-02"));
    office.quotas.account_for("kim").grant_extra(20);
    static_cast<void>(office.station.release("B-02"));
    const std::vector<std::pair<PrinterId, int>> expected{{"2-East", id}};
    LLD_CHECK(office.server.printed == expected);
    LLD_CHECK_EQ(office.quotas.account_for("kim").remaining(), 10);
}

// AC-4.2 (assumption A6) Given extra pages granted this month, when a new
// month starts, then the user has the normal monthly quota only.
// Kim gets 50 extra pages and uses 40 (500 + 50 - 40 = 510 left). After
// start_new_month, used and extra are both reset, so exactly the normal 500
// is left: the 10 unused extra pages are gone.
LLD_TEST(ac_4_2_extra_pages_do_not_carry_into_the_next_month) {
    Office office;
    QuotaAccount& kim = office.quotas.account_for("kim");
    kim.grant_extra(50);
    LLD_CHECK(kim.try_charge(40));
    kim.start_new_month();
    LLD_CHECK_EQ(kim.remaining(), 500);
}
// [/snippet:tests]
