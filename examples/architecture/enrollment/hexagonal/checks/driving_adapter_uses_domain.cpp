// Not part of the normal build. A driving adapter that reaches past the
// driving port into the domain. It is compiled with only what a driving
// adapter links, the driving port, so the compiler cannot find the
// domain header, and the arch_hex_driving_adapter_cannot_see_domain test
// expects that failure.
#include "course.hpp"
#include "enrollment_use_cases.hpp"

int main() {
    const domain::Course course{"CS101", "Software Design", 1};
    return course.capacity() == 1 ? 0 : 1;
}
