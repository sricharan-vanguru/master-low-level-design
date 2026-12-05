// Answer B to Q7: one budget per team.
#include <map>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "budget.hpp"
#include "jobs.hpp"
#include "lld_test.hpp"
#include "release_station.hpp"

using namespace variant_b;

namespace {

class FakeTeams : public TeamDirectory {
public:
    std::optional<TeamId> team_of(const UserId& user) const override {
        const auto found = teams.find(user);
        if (found == teams.end()) return std::nullopt;
        return found->second;
    }
    std::map<UserId, TeamId> teams{{"robin", "reports"}, {"kim", "reports"}, {"ana", "sales"}};
};

class RecordingPrintServer : public PrintServer {
public:
    void print(const PrinterId&, const PrintJob& job) override { printed.push_back(job.id); }
    std::vector<int> printed;
};

struct Office {
    Office() { budgets.set_budget("reports", 1600); }
    HeldJobs held;
    FakeTeams teams;
    TeamBudgets budgets;
    RecordingPrintServer server;
    ReleaseStation station{"2-East", held, teams, budgets, server};
};

}  // namespace

// [snippet:tests]
// Each test builds a fresh Office (defined above, not shown): robin and kim
// are in team "reports", which has 1600 pages; ana is in "sales", which has
// no budget until a test sets one; lee is in no team. The recording print
// server keeps the ID of every job it was asked to print.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, LLD_CHECK_EQ(actual, expected) records one if
// the two differ (and prints both), and LLD_CHECK_THROWS(expression, type)
// fails unless the expression throws that type. All come from lld_test.hpp.
// release is [[nodiscard]], so static_cast<void>(...) marks a result the
// test does not need; the tests do the same for job IDs from hold that they
// never use.

// Robin prints a 1500-page report from the shared 1600: allowed, because
// the whole team budget is available to any member. 1600 - 1500 = 100 left.
// budget_for(...)-> is safe here because "reports" always has a budget.
LLD_TEST(the_report_writer_can_use_most_of_the_team_budget) {
    Office office;
    const int report = office.held.hold("robin", "report.pdf", 1500);
    const ReleaseResult result = office.station.release("robin");
    LLD_CHECK(result.outcome == ReleaseOutcome::released);
    LLD_CHECK(office.server.printed == std::vector<int>{report});
    LLD_CHECK_EQ(office.budgets.budget_for("reports")->remaining(), 100);
}

// Kim's 200 pages leave 1400, which is less than robin's 1500, so the
// report is refused and stays held: one job printed, one still held.
LLD_TEST(teammates_share_one_balance_so_whoever_releases_first_wins) {
    Office office;
    static_cast<void>(office.held.hold("robin", "report.pdf", 1500));
    const int slides = office.held.hold("kim", "slides.pdf", 200);
    static_cast<void>(office.station.release("kim"));
    static_cast<void>(office.station.release("robin"));
    // Kim released first, so the report no longer fits.
    LLD_CHECK(office.server.printed == std::vector<int>{slides});
    LLD_CHECK_EQ(office.held.count(), 1);
}

// Both charge the same budget, yet used_by still tells them apart (G3).
// ana is not in this team and printed nothing, so used_by gives 0.
LLD_TEST(per_person_use_is_still_recorded) {
    Office office;
    static_cast<void>(office.held.hold("robin", "a.pdf", 300));
    static_cast<void>(office.held.hold("kim", "b.pdf", 50));
    static_cast<void>(office.station.release("robin"));
    static_cast<void>(office.station.release("kim"));
    const TeamBudget* reports = office.budgets.budget_for("reports");
    LLD_CHECK_EQ(reports->used_by("robin"), 300);
    LLD_CHECK_EQ(reports->used_by("kim"), 50);
    LLD_CHECK_EQ(reports->used_by("ana"), 0);
}

// Sales gets 100 pages; ana's 80-page flyer leaves 20 for sales, and the
// reports budget is untouched at 1600.
LLD_TEST(another_teams_printing_does_not_use_this_teams_pages) {
    Office office;
    office.budgets.set_budget("sales", 100);
    static_cast<void>(office.held.hold("ana", "flyer.pdf", 80));
    static_cast<void>(office.station.release("ana"));
    LLD_CHECK_EQ(office.budgets.budget_for("sales")->remaining(), 20);
    LLD_CHECK_EQ(office.budgets.budget_for("reports")->remaining(), 1600);
}

// Assumption B1. lee is in no team: team_of gives std::nullopt, so release
// stops before the loop and the job is still held.
LLD_TEST(a_user_in_no_team_prints_nothing_and_keeps_their_jobs) {
    Office office;
    static_cast<void>(office.held.hold("lee", "letter.docx", 40));
    const ReleaseResult result = office.station.release("lee");
    LLD_CHECK(result.outcome == ReleaseOutcome::no_team_budget);
    LLD_CHECK(office.server.printed.empty());
    LLD_CHECK_EQ(office.held.count(), 1);
}

// Assumption B1. ana is in "sales", but in this test sales has no budget,
// so budget_for returns nullptr and nothing prints.
LLD_TEST(a_team_with_no_budget_prints_nothing) {
    Office office;
    static_cast<void>(office.held.hold("ana", "flyer.pdf", 10));
    const ReleaseResult result = office.station.release("ana");
    LLD_CHECK(result.outcome == ReleaseOutcome::no_team_budget);
    LLD_CHECK(office.server.printed.empty());
}

// 1000 pages used. Raising the budget to 2000 leaves 2000 - 1000 = 1000.
// Lowering it to 500, below what is used, leaves 0, not -500.
LLD_TEST(changing_a_budget_keeps_the_pages_already_used) {
    Office office;
    static_cast<void>(office.held.hold("robin", "a.pdf", 1000));
    static_cast<void>(office.station.release("robin"));
    office.budgets.set_budget("reports", 2000);
    LLD_CHECK_EQ(office.budgets.budget_for("reports")->remaining(), 1000);
    office.budgets.set_budget("reports", 500);
    LLD_CHECK_EQ(office.budgets.budget_for("reports")->remaining(), 0);
}

// -1 is refused with std::invalid_argument, and the check happens before
// anything is stored, so the old budget of 1600 is still in place.
LLD_TEST(a_negative_budget_is_rejected) {
    Office office;
    LLD_CHECK_THROWS(office.budgets.set_budget("reports", -1), std::invalid_argument);
    LLD_CHECK_EQ(office.budgets.budget_for("reports")->remaining(), 1600);
}
// [/snippet:tests]
