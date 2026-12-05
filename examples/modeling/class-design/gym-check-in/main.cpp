#include <iostream>
#include <string>

#include "gym.hpp"

using namespace gym;

int main() {
    // [snippet:usage]
    Gym gym(2);  // at most two people inside at once
    // `{1}` builds a MemberId whose value is 1. Each Member is built right in
    // the call, then moved into the gym's map by enrol. Ana: unlimited until day 30. Ben: a
    // two-visit pass until day 60. Cy: unlimited until day 10. enrol's bool
    // result is not needed here, because the three IDs are all different.
    gym.enrol(Member({1}, "Ana", Membership::unlimited_until(30)));
    gym.enrol(Member({2}, "Ben", Membership::visit_pass(2, 60)));
    gym.enrol(Member({3}, "Cy", Membership::unlimited_until(10)));

    // A small helper (a lambda) for "this person arrives at the desk on this
    // day": it tries to check them in and prints the result. [&] lets it use
    // `gym` from the enclosing code by reference, not as a copy.
    auto arrive = [&](MemberId id, Day today) {
        const Member* member = gym.find(id);
        // Use the member's name if they are enrolled; otherwise show "#"
        // and the ID number, because there is no name to show.
        const std::string name = member != nullptr ? member->name() : "#" + std::to_string(id.value);
        std::cout << "day " << today << ", " << name << ": " << to_string(gym.check_in(id, today))
                  << '\n';
    };

    // Day 5: Ana comes in, then tries again; Ben comes in (the gym is now
    // full); Cy is refused, then admitted once Ana leaves.
    arrive({1}, 5);
    arrive({1}, 5);
    arrive({2}, 5);
    arrive({3}, 5);
    gym.check_out({1});
    arrive({3}, 5);
    gym.check_out({2});
    gym.check_out({3});

    // Day 12: Cy's membership ended on day 10. Ben uses the second and last
    // visit on the pass, leaves, and is refused on coming back. Ana is
    // suspended first, so Ana is refused. Nobody has ID 9.
    arrive({3}, 12);
    arrive({2}, 12);
    gym.check_out({2});
    arrive({2}, 12);
    gym.suspend({1});
    arrive({1}, 12);
    arrive({9}, 12);

    std::cout << "inside now: " << gym.people_inside() << '\n';
    // find returns a pointer; `*` turns it into the Member itself, and the
    // reference `ben` names it without copying. Safe only because ID 2 is
    // certainly enrolled: `*` on a nullptr would be undefined behaviour.
    const Member& ben = *gym.find({2});
    // value_or(-1) reads the number in the optional, or -1 if it is empty
    // (unlimited). Ben has a pass, so it prints the real count, 0.
    std::cout << "Ben: " << ben.visits_between(1, 31) << " visits this month, "
              << ben.membership().visits_left().value_or(-1) << " left\n";
    // [/snippet:usage]
}
