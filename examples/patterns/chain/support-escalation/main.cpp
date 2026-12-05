#include <cstddef>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "before.hpp"
#include "desk.hpp"
#include "handlers.hpp"
#include "rule_desk.hpp"
#include "ticket.hpp"

namespace {
void print(const Ticket& ticket, const Resolution& resolution) {
    std::cout << "  #" << ticket.id << ' ' << ticket.topic << " -> " << resolution.handled_by << ": "
              << resolution.action << '\n';
}
}  // namespace

int main() {
    const auto tickets = sample_tickets();

    // [snippet:before-usage]
    // `tickets` holds the six sample tickets. print is a small helper above
    // main (not shown) that writes one line: "#id topic -> who: what".
    // before::Levels{} is the default settings: every level on, the agent's
    // limit $50.00 and the manager's $500.00.
    std::cout << "before:\n";
    for (const Ticket& ticket : tickets) {
        print(ticket, before::route(ticket, before::Levels{}));
    }
    // [/snippet:before-usage]

    // [snippet:usage]
    // Build the standard chain: bot -> billing agent -> engineer -> manager.
    // std::make_unique creates the bot on the heap and returns the
    // unique_ptr that owns it. The map is the bot's articles, topic first.
    auto chain = std::make_unique<FaqBot>(std::map<std::string, std::string>{
        {"password reset", "help/reset-password"},
    });
    // Each then() links a new handler after the previous one and returns a
    // reference to the new one, so the next .then() links after it. The
    // bot owns the agent, the agent owns the engineer, and so on. The
    // limits are in cents: 50'00 is $50.00, 500'00 is $500.00.
    chain->then(std::make_unique<BillingAgent>(50'00))
        .then(std::make_unique<Engineer>())
        .then(std::make_unique<Manager>(500'00));
    // Hand the whole chain to the desk. std::move is needed because a
    // unique_ptr cannot be copied; afterwards `chain` is null, and the
    // unique_ptr<FaqBot> has become the desk's unique_ptr<Handler>.
    SupportDesk desk{std::move(chain)};

    std::cout << "chain:\n";
    // Keep each answer, so the rule list below can be compared with it.
    std::vector<Resolution> chain_results;
    for (const Ticket& ticket : tickets) {
        chain_results.push_back(desk.route(ticket));
        print(ticket, chain_results.back());  // back(): the answer just added
    }
    std::cout << "unhandled: " << desk.unhandled() << '\n';

    // A small team: no billing agent, no engineer.
    // The same handler classes, a shorter chain: bot -> manager. Nothing in
    // the handlers changes; only the building code does (FR-2).
    auto small_chain = std::make_unique<FaqBot>(std::map<std::string, std::string>{
        {"password reset", "help/reset-password"},
    });
    small_chain->then(std::make_unique<Manager>(500'00));
    SupportDesk small_desk{std::move(small_chain)};

    std::cout << "small team:\n";
    for (const Ticket& ticket : tickets) {
        print(ticket, small_desk.route(ticket));
    }
    std::cout << "unhandled: " << small_desk.unhandled() << '\n';
    // [/snippet:usage]

    // [snippet:rule-usage]
    // Route the same six tickets through the rule list, and count how many
    // answers match the chain's, in both who and what. Ticket i's chain
    // answer is chain_results[i], because both were filled in ticket order.
    // std::size_t is the unsigned type that sizes and indexes use, so `i`
    // compares with tickets.size() without a signed/unsigned warning.
    RuleDesk rules = make_standard_rule_desk();
    std::size_t same = 0;
    for (std::size_t i = 0; i < tickets.size(); ++i) {
        const Resolution resolution = rules.route(tickets[i]);
        if (resolution.handled_by == chain_results[i].handled_by && resolution.action == chain_results[i].action) {
            ++same;
        }
    }
    std::cout << "rule list: same as the chain for " << same << " of " << tickets.size()
              << " tickets; unhandled: " << rules.unhandled() << '\n';
    // [/snippet:rule-usage]
}
