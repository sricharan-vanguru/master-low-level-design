// Runs the release use case for a morning at the office.
#include <iostream>
#include <map>
#include <optional>
#include <utility>

#include "jobs.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace print_release;
using std::chrono::hours;
using std::chrono::minutes;

// In-memory stand-ins for the badge system and the print server.
class StaffBadges : public BadgeDirectory {
public:
    explicit StaffBadges(std::map<BadgeId, UserId> owners) : owners_(std::move(owners)) {}
    std::optional<UserId> owner_of(const BadgeId& badge) const override {
        const auto found = owners_.find(badge);
        if (found == owners_.end()) return std::nullopt;
        return found->second;
    }

private:
    std::map<BadgeId, UserId> owners_;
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
    // The two outside systems. StaffBadges and ConsolePrintServer are small
    // stand-ins defined above main: B-01 is robin's badge, B-02 is kim's,
    // and "printing" writes a line to the console.
    const StaffBadges badges({{"B-01", "robin"}, {"B-02", "kim"}});
    ConsolePrintServer server;
    HeldJobs held;
    Quotas quotas(500);  // every user starts each month with 500 pages
    // Kim has already printed 480 pages this month, leaving 20.
    // static_cast<void> says the true/false answer is ignored on purpose.
    static_cast<void>(quotas.account_for("kim").try_charge(480));

    // Two printers in the building. Both stations refer to the same badges,
    // held jobs, quotas, and server, which are declared above them and so
    // outlive them.
    ReleaseStation east("2-East", badges, held, quotas, server);
    ReleaseStation west("3-West", badges, held, quotas, server);

    // Times are minutes since midnight on day one: 09:00, 09:05, and so on.
    // hold returns the new job's ID, which this demo does not need.
    const minutes nine = hours{9};
    held.hold("robin", "budget.xlsx", 12, nine);
    held.hold("robin", "minutes.docx", 3, nine + minutes{5});
    held.hold("kim", "contract.pdf", 30, nine + minutes{10});
    held.hold("kim", "memo.docx", 5, nine + minutes{12});

    // A small helper: badge in at a station and show what its panel says.
    // [] captures nothing; the station and badge come in as arguments.
    const auto badge_in = [](ReleaseStation& station, const BadgeId& badge) {
        const ReleaseResult result = station.release(badge);
        std::cout << badge << ": " << panel_text(result) << '\n';
    };

    badge_in(east, "B-17");  // nobody owns B-17: nothing prints
    badge_in(east, "B-01");  // robin: both jobs fit (12 + 3 of 500) and print
    badge_in(east, "B-01");  // robin again: nothing is left to print
    // kim has 20 pages left: the 30-page contract is refused and stays held,
    // the 5-page memo prints, leaving 15.
    badge_in(west, "B-02");
    quotas.account_for("kim").grant_extra(20);  // 15 + 20 = 35 pages left
    badge_in(west, "B-02");  // now the contract fits: 35 - 30 = 5 left
    std::cout << "robin has " << quotas.account_for("robin").remaining() << " pages left, kim has "
              << quotas.account_for("kim").remaining() << '\n';

    // Expiry. A job held at 10:00 on day one reaches 24 hours at 10:00 on
    // day two (24 h + 10 h). One minute earlier it is kept; at 10:00 it goes.
    const minutes ten = hours{10};
    held.hold("kim", "draft.docx", 2, ten);
    const minutes next_day = hours{24};
    std::cout << "expired at 09:59 next day: " << held.expire(next_day + ten - minutes{1}) << '\n';
    std::cout << "expired at 10:00 next day: " << held.expire(next_day + ten) << '\n';
    std::cout << "held jobs: " << held.count() << '\n';
    // [/snippet:usage]
}
