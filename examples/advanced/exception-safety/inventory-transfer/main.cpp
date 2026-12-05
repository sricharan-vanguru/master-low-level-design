#include "warehouse.hpp"

#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// An audit store that prints each record, or throws when `unavailable`.
class PrintingAudit : public inv::AuditSink {
public:
    void record(const std::string& entry) override {
        if (unavailable) throw std::runtime_error("audit store unavailable");
        std::cout << "  recorded: " << entry << '\n';
    }
    bool unavailable = false;
};

void show(const inv::Warehouse& north, const inv::Warehouse& south) {
    for (const inv::Warehouse* w : {&north, &south}) {
        std::cout << "  " << w->name() << ": bolt " << w->count("bolt") << ", nut " << w->count("nut")
                  << '\n';
    }
}

// The type "pointer to a Warehouse member function that takes these
// three arguments and returns nothing". All three send functions fit it,
// so main can pass any of them to try_transfer.
using Send = void (inv::Warehouse::*)(inv::Warehouse&, const std::vector<inv::Line>&,
                                      inv::AuditSink&);

// Runs one transfer that fails, and shows what each version leaves behind.
// Every call starts from new warehouses: North with 10 bolts and 4 nuts,
// South with 1 bolt. std::invoke(send, north, south, lines, audit) calls
// north.send(south, lines, audit) for whichever function `send` points at.
void try_transfer(const std::string& title, Send send, const std::vector<inv::Line>& lines,
                  bool audit_fails) {
    inv::Warehouse north("North");
    inv::Warehouse south("South");
    north.receive("bolt", 10);
    north.receive("nut", 4);
    south.receive("bolt", 1);
    PrintingAudit audit;
    audit.unavailable = audit_fails;

    std::cout << title << '\n';
    try {
        std::invoke(send, north, south, lines, audit);
    } catch (const std::exception& error) {
        std::cout << "  failed: " << error.what() << '\n';
    }
    show(north, south);
}

}  // namespace

// [snippet:main]
// Each try_transfer call gets fresh warehouses (North: 10 bolts, 4 nuts;
// South: 1 bolt), runs one send function, catches and prints any
// exception, and prints both warehouses. &inv::Warehouse::send_line_by_line
// is a pointer to that member function, so the same helper can run each
// version. The last argument says whether the audit store fails.
int main() {
    // Asks for more nuts than North has; the bolts line comes first.
    // Each {"bolt", 3} is one Line: an item and a quantity.
    const std::vector<inv::Line> too_many_nuts{{"bolt", 3}, {"nut", 5}};
    try_transfer("line by line, not enough nuts", &inv::Warehouse::send_line_by_line,
                 too_many_nuts, false);
    try_transfer("send, not enough nuts", &inv::Warehouse::send, too_many_nuts, false);

    // Enough of everything, but the record cannot be written.
    const std::vector<inv::Line> fine{{"bolt", 3}, {"nut", 2}};
    std::cout << '\n';
    try_transfer("line by line, audit fails", &inv::Warehouse::send_line_by_line, fine, true);
    try_transfer("by copy, audit fails", &inv::Warehouse::send_by_copy, fine, true);
    try_transfer("send, audit fails", &inv::Warehouse::send, fine, true);

    // South has no nut entry yet, so send must prepare one.
    std::cout << '\n';
    try_transfer("send, nothing fails", &inv::Warehouse::send, {{"bolt", 3}, {"nut", 4}}, false);
}
// [/snippet:main]
