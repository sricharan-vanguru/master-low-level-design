#include <stdexcept>
#include <string>
#include <vector>

#include "before.hpp"
#include "document.hpp"
#include "lld_test.hpp"
#include "scenario.hpp"
#include "variant_form.hpp"

namespace {
Document in_review() {
    Document doc{"Guide", "Ana", "Hello."};
    doc.submit();
    return doc;
}
}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) fails,
// and prints both values, unless they are equal. Both come from the site's
// small test header, lld_test.hpp.
// Pins the bug in the enum + switch version: approvals from a rejected
// review are still counted in the next one.
LLD_TEST(before_a_rejected_review_leaks_its_approvals) {
    before::Document doc{"Guide", "Ana", "Hello."};
    doc.submit();
    doc.approve("Ben");
    doc.reject("Chen", "too short");
    doc.edit("Hello, and welcome.");
    doc.submit();
    // A brand-new review, yet Ben's approval from the rejected one counts.
    LLD_CHECK_EQ(doc.describe(), std::string{"in review (1 of 2 approvals)"});
    doc.approve("Chen");  // one approval in this review...
    LLD_CHECK_EQ(doc.describe(), std::string{"published"});  // ...and it is published
}
// [/snippet:before-tests]

// [snippet:tests]
// LLD_CHECK(condition) fails if the condition is false. LLD_CHECK_THROWS(
// expression, type) fails unless the expression throws that type.
//
// Walks one document through every stage and tries the events that stage
// does not allow: each must throw std::logic_error.
LLD_TEST(each_state_refuses_the_events_it_does_not_allow) {
    Document doc{"Guide", "Ana", "Hello."};
    LLD_CHECK_THROWS(doc.approve("Ben"), std::logic_error);  // draft
    LLD_CHECK_THROWS(doc.revise(), std::logic_error);
    doc.submit();
    LLD_CHECK_THROWS(doc.edit("x"), std::logic_error);  // in review
    LLD_CHECK_THROWS(doc.submit(), std::logic_error);
    LLD_CHECK_THROWS(doc.archive(), std::logic_error);
    doc.approve("Ben");
    doc.approve("Chen");
    LLD_CHECK_EQ(doc.status(), std::string_view{"published"});
    LLD_CHECK_THROWS(doc.edit("x"), std::logic_error);
    LLD_CHECK_THROWS(doc.reject("Ben", "late"), std::logic_error);
    doc.archive();
    // A list of four events to try on the archived document. Each lambda
    // captures nothing, and the `+` in front turns it into a plain function
    // pointer, void(*)(Document&). That gives all four the same type, which
    // a brace list needs (four lambdas would be four different types).
    for (auto event : {+[](Document& d) { d.edit("x"); }, +[](Document& d) { d.submit(); },
                       +[](Document& d) { d.revise(); }, +[](Document& d) { d.archive(); }}) {
        LLD_CHECK_THROWS(event(doc), std::logic_error);  // archived refuses everything
    }
}

// in_review() (a helper at the top of this file) returns a new document
// that has just been submitted. The author, Ana, cannot approve; Ben
// cannot approve twice; only Chen's approval, the second, publishes.
LLD_TEST(a_review_needs_two_different_reviewers_other_than_the_author) {
    Document doc = in_review();
    LLD_CHECK_THROWS(doc.approve("Ana"), std::invalid_argument);
    doc.approve("Ben");
    LLD_CHECK_THROWS(doc.approve("Ben"), std::invalid_argument);
    LLD_CHECK_EQ(doc.status(), std::string_view{"in review"});
    doc.approve("Chen");
    LLD_CHECK_EQ(doc.status(), std::string_view{"published"});
    LLD_CHECK_EQ(doc.version(), 1);
}

// The fix for the before-version bug, checked: after a rejection, the next
// review starts at 0 approvals, and Ben may approve again.
LLD_TEST(a_rejected_document_starts_its_next_review_from_zero) {
    Document doc = in_review();
    doc.approve("Ben");
    doc.reject("Chen", "too short");
    LLD_CHECK_EQ(doc.describe(), std::string{"draft (returned: too short)"});
    doc.submit();
    LLD_CHECK_EQ(doc.describe(), std::string{"in review (0 of 2 approvals)"});
    doc.approve("Ben");  // allowed again: this is a new review
    LLD_CHECK_EQ(doc.status(), std::string_view{"in review"});
}

// The version counts publications: revise goes back to draft at v1, and
// only the second publication makes it v2. The edit is kept in the data.
LLD_TEST(revising_keeps_the_version_and_republishing_raises_it) {
    Document doc = in_review();
    doc.approve("Ben");
    doc.approve("Chen");
    doc.revise();
    LLD_CHECK_EQ(doc.version(), 1);
    doc.edit("Hello again.");
    doc.submit();
    doc.approve("Ben");
    doc.approve("Chen");
    LLD_CHECK_EQ(doc.version(), 2);
    LLD_CHECK(doc.data().content == "Hello again.");
}

// Bad input is refused: no document without a title or an author, and an
// empty document cannot be submitted (it stays a draft).
LLD_TEST(empty_documents_and_missing_authors_are_refused) {
    LLD_CHECK_THROWS(Document("", "Ana", "Hello."), std::invalid_argument);
    LLD_CHECK_THROWS(Document("Guide", "", "Hello."), std::invalid_argument);
    Document doc{"Guide", "Ana", ""};
    LLD_CHECK_THROWS(doc.submit(), std::logic_error);
    LLD_CHECK_EQ(doc.status(), std::string_view{"draft"});
}

// The variant form's log must equal the state-object log line for line,
// and the enum + switch log must differ in exactly two lines (in main's
// output, those are steps 7 and 8).
LLD_TEST(the_variant_form_tells_the_same_story) {
    LLD_CHECK(review_story<var::Document>() == review_story<Document>());
    const std::vector<std::string> with_switch = review_story<before::Document>();
    const std::vector<std::string> with_objects = review_story<Document>();
    int differences = 0;
    for (std::size_t i = 0; i < with_objects.size(); ++i) {
        // Count 1 for each line that differs. Both logs have 13 lines.
        differences += with_switch[i] != with_objects[i] ? 1 : 0;
    }
    LLD_CHECK_EQ(differences, 2);  // both caused by the leaked approval
}
// [/snippet:tests]
