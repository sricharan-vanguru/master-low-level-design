#include <chrono>
#include <iostream>
#include <map>
#include <optional>

#include "jobs.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace print_release;

namespace {

// [snippet:usage]
// A stand-in badge system that the demo can switch off. Setting reachable
// to false makes owner_of throw BadgeSystemUnavailable, as a real lookup
// that timed out would; otherwise it looks the badge up in a fixed map.
class StaffBadges : public BadgeDirectory {
public:
    bool reachable = true;
    std::optional<UserId> owner_of(const BadgeId& badge) const override {
        if (!reachable) throw BadgeSystemUnavailable("badge lookup timed out");
        const auto found = owners_.find(badge);
        if (found == owners_.end()) return std::nullopt;
        return found->second;
    }

private:
    std::map<BadgeId, UserId> owners_{{"B-01", "robin"}, {"B-02", "kim"}};
};

// Prints to the console, and can be told to fail the next job.
// Each failure is one-shot: the setting is cleared as soon as it is used,
// so only the next call to print fails and later calls print normally.
// (Within one release, the station sends no more jobs after a failure.)
class ConsolePrintServer : public PrintServer {
public:
    std::optional<int> jam_after;  // pages printed before the next job jams
    bool offline = false;

    PrintReport print(const PrinterId& printer, const PrintJob& job) override {
        std::cout << "  [" << printer << "] " << job.document;
        // Offline before the first page: report 0 pages printed.
        if (offline) {
            offline = false;
            std::cout << ": printer offline\n";
            return {PrintStatus::offline, 0};
        }
        // value_or: the jam count if one is set, otherwise every page.
        // The last page is first_page + printed - 1: pages 5 to 10 is 6 pages.
        const int printed = jam_after.value_or(job.pages);
        std::cout << " pages " << job.first_page << "-" << job.first_page + printed - 1;
        if (jam_after) {
            // reset() empties the optional, so the next job will not jam.
            jam_after.reset();
            std::cout << ", then jammed\n";
            return {PrintStatus::jammed, printed};
        }
        std::cout << '\n';
        return {PrintStatus::completed, printed};
    }
};

// Prints the badge and the panel text for one release.
void show(const BadgeId& badge, const ReleaseResult& result) {
    std::cout << badge << ": " << panel_text(result) << '\n';
}
// [/snippet:usage]

}  // namespace

int main() {
    using std::chrono::hours;
    StaffBadges badges;
    ConsolePrintServer server;
    HeldJobs held;
    Quotas quotas(500);
    ReleaseStation east("2-East", badges, held, quotas, server);
    ReleaseStation west("3-West", badges, held, quotas, server);

    const Minutes ten = hours{10};
    held.hold("robin", "report.pdf", 10, ten);
    held.hold("robin", "notes.txt", 2, ten);
    held.hold("kim", "memo.docx", 3, ten);

    badges.reachable = false;
    show("B-01", east.release("B-01"));
    badges.reachable = true;

    server.jam_after = 4;
    show("B-01", east.release("B-01"));
    std::cout << "robin has " << quotas.account_for("robin").remaining() << " pages left\n";

    show("B-01", west.release("B-01"));
    std::cout << "robin has " << quotas.account_for("robin").remaining() << " pages left\n";

    server.offline = true;
    show("B-02", west.release("B-02"));
    std::cout << "kim has " << quotas.account_for("kim").remaining() << " pages left\n";
    show("B-02", east.release("B-02"));
    std::cout << "held jobs: " << held.count() << '\n';
}
