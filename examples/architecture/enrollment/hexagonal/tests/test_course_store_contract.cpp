#include "course_store.hpp"
#include "lld_test.hpp"
#include "memory_courses.hpp"

// [snippet:contract]
// What every CourseStore adapter must do, written once. The in-memory
// adapter runs it today; a database adapter would run the same checks.
//
// LLD_TEST(name) defines one test; LLD_CHECK(condition) records a
// failure if the condition is false; LLD_CHECK_EQ(actual, expected)
// records one, printing both values, unless they are equal. They come
// from the site's test header, lld_test.hpp.
namespace {

// Takes the port, CourseStore&, not any one adapter, so every adapter
// can be passed in and held to the same promises. `store` must start
// empty. Each step checks one sentence of the port's comments.
void check_course_store_contract(core::CourseStore& store) {
    // add: true for a new code, false for a taken one.
    LLD_CHECK(store.add(domain::Course{"CS101", "Software Design", 1}));
    LLD_CHECK(!store.add(domain::Course{"CS101", "Another Title", 5}));  // code taken
    // find: nothing for an unknown code.
    LLD_CHECK(!store.find("CS999").has_value());

    // find: a copy. Enrolling S1 in the copy must leave the stored course
    // as it was. (Course::enroll's result is not needed here.)
    std::optional<domain::Course> copy = store.find("CS101");
    LLD_CHECK(copy.has_value());
    copy->enroll("S1");
    LLD_CHECK(store.find("CS101")->seated().empty());  // a copy, until saved

    // save: now the change is kept. The title check also shows that the
    // refused second add stored nothing: the course is still the first one.
    store.save(*copy);
    // Keep the returned copy in a variable: a reference into it, such as
    // title(), would dangle once the temporary optional is gone.
    const std::optional<domain::Course> saved = store.find("CS101");
    LLD_CHECK(saved.has_value());
    LLD_CHECK_EQ(saved->seated().size(), std::size_t{1});
    LLD_CHECK_EQ(saved->title(), std::string{"Software Design"});
}

}  // namespace

// The only test today: run the contract on a fresh in-memory store. A
// database adapter would add one more test like this, on an empty table.
LLD_TEST(memory_courses_keeps_the_course_store_contract) {
    adapters::MemoryCourses store;
    check_course_store_contract(store);
}
// [/snippet:contract]
