// The report writer's month under answer B: one budget per team.
#include <iostream>
#include <map>
#include <optional>
#include <utility>

#include "budget.hpp"
#include "jobs.hpp"
#include "release_station.hpp"

using namespace variant_b;

// An in-memory stand-in for HR's team directory.
class StaticTeams : public TeamDirectory {
public:
    explicit StaticTeams(std::map<UserId, TeamId> teams) : teams_(std::move(teams)) {}
    std::optional<TeamId> team_of(const UserId& user) const override {
        const auto found = teams_.find(user);
        if (found == teams_.end()) return std::nullopt;
        return found->second;
    }

private:
    std::map<UserId, TeamId> teams_;
};

class ConsolePrintServer : public PrintServer {
public:
    void print(const PrinterId& printer, const PrintJob& job) override {
        std::cout << "  [" << printer << "] " << job.document << ", " << job.pages
                  << " pages, for " << job.owner << '\n';
    }
};

int main() {
    // [snippet:usage]
    HeldJobs held;
    const StaticTeams teams({{"robin", "reports"}, {"kim", "reports"}});
    TeamBudgets budgets;
    ConsolePrintServer server;
    ReleaseStation east("2-East", held, teams, budgets, server);

    budgets.set_budget("reports", 1600);

    static_cast<void>(held.hold("robin", "monthly-report.pdf", 1500));
    static_cast<void>(held.hold("kim", "slides.pdf", 200));
    static_cast<void>(held.hold("lee", "letter.docx", 40));

    std::cout << "Answer B: one budget per team\n";
    for (const char* user : {"robin", "kim", "lee"}) {
        const ReleaseResult result = east.release(user);
        if (result.outcome == ReleaseOutcome::no_team_budget) {
            std::cout << user << ": no team budget; nothing printed\n";
            continue;
        }
        for (const JobResult& job : result.jobs) {
            if (job.outcome == JobOutcome::over_team_budget) {
                std::cout << user << ": job " << job.job_id << " not printed: team budget used up\n";
            }
        }
    }
    const TeamBudget* reports = budgets.budget_for("reports");
    std::cout << "team reports: " << reports->remaining() << " pages left (robin "
              << reports->used_by("robin") << ", kim " << reports->used_by("kim") << ")\n";
    std::cout << "held jobs: " << held.count() << '\n';
    // [/snippet:usage]
}
