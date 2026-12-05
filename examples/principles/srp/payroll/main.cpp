// The same week, run through the old Employee class and the new split.
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "bank_export.hpp"
#include "before.hpp"
#include "pay.hpp"
#include "timesheet.hpp"
#include "workload.hpp"

namespace {

struct Person {
    std::string name;
    int hourly_cents;
    std::vector<std::pair<Day, int>> shifts;
};

const std::vector<Person> people{
    {"Ana", 2000,
     {{Day::monday, 480}, {Day::tuesday, 480}, {Day::wednesday, 480}, {Day::thursday, 480},
      {Day::friday, 480}}},
    {"Ben", 2000,
     {{Day::monday, 540}, {Day::tuesday, 540}, {Day::wednesday, 540}, {Day::thursday, 540},
      {Day::friday, 540}}},
    {"Cy", 1800, {{Day::monday, 240}, {Day::saturday, 480}, {Day::sunday, 480}}},
};

}  // namespace

int main() {
    std::cout << "-- before: one Employee class --\n";
    for (const Person& person : people) {
        before::Employee employee{person.name, person.hourly_cents};
        for (const auto& [day, minutes] : person.shifts) employee.add_shift(day, minutes);
        std::cout << employee.payroll_line() << (employee.overworked() ? "  overworked" : "")
                  << '\n';
    }

    // [snippet:usage]
    // `people` (defined above main, not shown) lists each person's name,
    // hourly rate in cents, and shifts as (day, minutes) pairs: Ana 5 x 8 h,
    // Ben 5 x 9 h, Cy 4 h Monday, 8 h Saturday, 8 h Sunday.
    std::cout << "-- after: facts, pay, workload, bank format --\n";
    std::vector<Timesheet> weeks;  // kept for the workload report at the end
    for (const Person& person : people) {
        // Record the facts first. Timesheet{person.name} copies the name.
        Timesheet week{person.name};
        // Each shift is a std::pair; `const auto& [day, minutes]` unpacks
        // it into two names (a structured binding).
        for (const auto& [day, minutes] : person.shifts) week.add_shift(day, minutes);
        // Finance works out the pay from the facts plus the rate, and the
        // bank's format turns name and pay into one line. Each module is
        // called with only what it needs.
        std::cout << bank_export::line(week.employee(), pay::weekly_pay_cents(week, person.hourly_cents))
                  << '\n';
        // std::move hands this timesheet to the vector instead of copying
        // it; `week` is not used again after this line.
        weeks.push_back(std::move(week));
    }
    // Operations' report reads the same facts with its own rule. The
    // vector of names it returns is a temporary, and a range-for keeps a
    // temporary alive until the loop ends, so this is safe.
    std::cout << "over the workload limit:";
    for (const std::string& name : workload::overworked(weeks)) std::cout << ' ' << name;
    std::cout << '\n';
    // [/snippet:usage]
}
