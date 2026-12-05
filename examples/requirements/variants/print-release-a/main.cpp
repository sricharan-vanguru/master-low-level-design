// The report writer's month under answer A: a quota per person.
#include <iostream>

#include "jobs.hpp"
#include "quota.hpp"
#include "release_station.hpp"

using namespace variant_a;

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
    Quotas quotas(500);
    ConsolePrintServer server;
    ReleaseStation east("2-East", held, quotas, server);

    // The REQ-09 decision: facilities raises the report writer's quota (FR-6).
    quotas.account_for("robin").set_monthly_pages(2000);

    static_cast<void>(held.hold("robin", "monthly-report.pdf", 1500));
    static_cast<void>(held.hold("kim", "slides.pdf", 200));
    static_cast<void>(held.hold("lee", "letter.docx", 40));

    std::cout << "Answer A: a quota per person\n";
    for (const char* user : {"robin", "kim", "lee"}) {
        static_cast<void>(east.release(user));
    }
    for (const char* user : {"robin", "kim", "lee"}) {
        std::cout << user << ": " << quotas.account_for(user).remaining() << " pages left\n";
    }
    std::cout << "held jobs: " << held.count() << '\n';
    // [/snippet:usage]
}
