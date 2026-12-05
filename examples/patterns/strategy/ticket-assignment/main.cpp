#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "function_form.hpp"
#include "help_desk.hpp"
#include "rules.hpp"
#include "template_form.hpp"

namespace {
std::vector<Agent> team() {
    return {{"Asha", {"billing"}}, {"Ben", {"network"}}, {"Chen", {"billing", "network"}}};
}

const std::vector<Ticket> tickets{{1, "Invoice shows the wrong total", "billing"},
                                  {2, "Wi-Fi drops every hour", "network"},
                                  {3, "Cannot log in", ""},
                                  {4, "Refund not received", "billing"},
                                  {5, "VPN will not connect", "network"},
                                  {6, "Printer offline", ""},
                                  {7, "Password reset", ""}};

void show(const Ticket& ticket, const std::optional<std::string>& agent) {
    std::cout << "  #" << ticket.id << ' ' << ticket.subject << " -> "
              << agent.value_or("waiting: nobody available") << '\n';
}
}  // namespace

int main() {
    // [snippet:usage]
    // team() returns Asha (billing), Ben (network), and Chen (both).
    // std::make_unique<RoundRobin>() creates the rule and hands its
    // ownership to the desk.
    HelpDesk desk{team(), std::make_unique<RoundRobin>()};
    std::cout << "round robin:\n";
    for (std::size_t i = 0; i < 3; ++i) {  // tickets 1 to 3 (indexes 0 to 2)
        show(tickets[i], desk.assign(tickets[i]));
    }

    // Change the rule while running. The old RoundRobin is destroyed here;
    // the tickets it assigned stay with their agents.
    desk.set_available("Ben", false);
    desk.set_rule(std::make_unique<SkillMatch>());
    std::cout << "Ben is offline; switching to skill match:\n";
    for (std::size_t i = 3; i < 6; ++i) {
        show(tickets[i], desk.assign(tickets[i]));
    }

    std::cout << "open tickets:";
    for (const Agent& agent : desk.agents()) {
        std::cout << ' ' << agent.name << ' ' << agent.open_tickets;
    }
    std::cout << '\n';

    // With nobody available, assign returns nullopt and changes nothing;
    // show() prints "waiting" for it.
    desk.set_available("Asha", false);
    desk.set_available("Chen", false);
    std::cout << "everyone is offline:\n";
    show(tickets[6], desk.assign(tickets[6]));
    // [/snippet:usage]

    // [snippet:function-usage]
    // A one-off rule for the weekend, written where it is used.
    // The lambda is the second constructor argument. It is stored inside
    // the desk's std::function. It picks Chen if Chen is available, and
    // otherwise nobody. The explicit `-> std::optional<std::size_t>` is
    // needed because it returns both an index and std::nullopt.
    fn::HelpDesk weekend{team(), [](const Ticket&, std::span<const Agent> agents)
                                     -> std::optional<std::size_t> {
                             for (std::size_t i = 0; i < agents.size(); ++i) {
                                 if (agents[i].name == "Chen" && agents[i].available) {
                                     return i;  // Chen is on call
                                 }
                             }
                             return std::nullopt;
                         }};
    std::cout << "weekend, function form:\n";
    show(tickets[0], weekend.assign(tickets[0]));
    // [/snippet:function-usage]

    // [snippet:template-usage]
    // The rule is part of the type: this desk is always least busy. The
    // rule argument is left out, so a default-made LeastBusy is used.
    tmpl::HelpDesk<LeastBusy> simple{team()};
    std::cout << "least busy, template form:\n";
    for (std::size_t i = 0; i < 3; ++i) {
        show(tickets[i], simple.assign(tickets[i]));
    }
    // [/snippet:template-usage]
}
