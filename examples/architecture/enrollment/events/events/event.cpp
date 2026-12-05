#include "event.hpp"

namespace events {

namespace {

template <typename... Handlers>
struct Overloaded : Handlers... {
    using Handlers::operator()...;
};
template <typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;

}  // namespace

std::string describe(const Event& event) {
    return std::visit(
        Overloaded{
            [](const domain::StudentSeated& e) {
                return e.student.text() + " seated in " + e.course.text();
            },
            [](const domain::StudentWaitlisted& e) {
                return e.student.text() + " waiting for " + e.course.text() + ", position " +
                       std::to_string(e.position);
            },
            [](const domain::StudentPromoted& e) {
                return e.student.text() + " promoted into " + e.course.text();
            },
            [](const billing::FeeCharged& e) {
                return e.student.text() + " charged " + std::to_string(e.amount) + " for " +
                       e.course.text();
            },
        },
        event);
}

}  // namespace events
