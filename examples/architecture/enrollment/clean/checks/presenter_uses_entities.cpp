// Not part of the normal build. Console code that reaches past the
// request and response models into the entities. It is linked with
// the console library and nothing else, so it sees exactly what console
// code sees; the compiler cannot find the entity header, and the
// arch_clean_console_cannot_see_entities test expects that failure.
#include "course.hpp"
#include "models.hpp"

int main() {
    const entities::Course course{"CS101", "Software Design", 1};
    return course.capacity() == 1 ? 0 : 1;
}
