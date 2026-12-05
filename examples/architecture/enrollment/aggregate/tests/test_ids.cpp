#include "ids.hpp"
#include "lld_test.hpp"

// [snippet:ids-tests]
// LLD_TEST and LLD_CHECK come from lld_test.hpp, as in the course tests.
// Proves parse's rules with a few good and bad cases each: small letters,
// a dash, a bare "S", and digits with no "S" are all refused.
// has_value() is true when the optional holds an id.
LLD_TEST(only_well_formed_text_becomes_an_id) {
    LLD_CHECK(domain::CourseCode::parse("CS101").has_value());
    LLD_CHECK(domain::CourseCode::parse("MATH201").has_value());
    LLD_CHECK(!domain::CourseCode::parse("cs101").has_value());
    LLD_CHECK(!domain::CourseCode::parse("CS-1").has_value());
    LLD_CHECK(domain::StudentId::parse("S12").has_value());
    LLD_CHECK(!domain::StudentId::parse("S").has_value());
    LLD_CHECK(!domain::StudentId::parse("12").has_value());
}

// Proves the defaulted comparisons: equal text means equal ids, and order
// follows the text ("CS101" sorts before "MA101"), as map keys need.
// The * takes the id out of each optional; these texts are known valid.
LLD_TEST(ids_with_the_same_text_are_equal) {
    LLD_CHECK(*domain::StudentId::parse("S1") == *domain::StudentId::parse("S1"));
    LLD_CHECK(*domain::CourseCode::parse("CS101") < *domain::CourseCode::parse("MA101"));
}
// [/snippet:ids-tests]
