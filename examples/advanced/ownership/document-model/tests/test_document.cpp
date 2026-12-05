#include "document.hpp"

#include <lld_test.hpp>

#include <stdexcept>
#include <string>

using doc::Document;
using doc::ParagraphId;

namespace {

Document two_sections() {
    Document document;
    document.add_section("A");
    document.add_section("B");
    return document;
}

}  // namespace

// [snippet:tree-tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false; LLD_CHECK_EQ(actual, expected) does the same
// for an equality and prints both values when they differ; and
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
//
// Every test starts from two_sections(), a helper earlier in this file
// that returns a Document with sections "A" (position 0) and "B" (1).

// Proves: numbers come from section position and paragraph position,
// both counted from 1.
LLD_TEST(paragraphs_are_numbered_by_section_and_position) {
    Document document = two_sections();
    const ParagraphId first = document.add_paragraph(0, "one");
    const ParagraphId second = document.add_paragraph(0, "two");
    const ParagraphId third = document.add_paragraph(1, "three");
    // number() returns an optional, so it is compared with an optional
    // holding the expected text.
    LLD_CHECK(document.number(first) == std::optional<std::string>("1.1"));
    LLD_CHECK(document.number(second) == std::optional<std::string>("1.2"));
    LLD_CHECK(document.number(third) == std::optional<std::string>("2.1"));
}

// Proves D2: after a move, find() returns the same address as before,
// the back-pointer names the new section, the old section is empty, and
// the number has changed to match the new place.
LLD_TEST(a_moved_paragraph_is_the_same_object_with_a_new_section) {
    Document document = two_sections();
    const ParagraphId id = document.add_paragraph(0, "text");
    // `before` is kept across a change only to compare addresses; it is
    // never used to read the paragraph after the move.
    const doc::Paragraph* before = document.find(id);
    document.move_paragraph(id, 1);
    LLD_CHECK(document.find(id) == before);
    LLD_CHECK_EQ(document.find(id)->section().title(), std::string("B"));
    LLD_CHECK_EQ(document.section(0).paragraph_count(), std::size_t{0});
    LLD_CHECK(document.number(id) == std::optional<std::string>("2.1"));
}

// Proves: moving into the section it is already in throws
// invalid_argument, a section that does not exist throws out_of_range,
// and after both refusals the paragraph is still 1.1.
LLD_TEST(moving_into_its_own_section_is_refused_and_changes_nothing) {
    Document document = two_sections();
    const ParagraphId id = document.add_paragraph(0, "text");
    LLD_CHECK_THROWS(document.move_paragraph(id, 0), std::invalid_argument);
    LLD_CHECK_THROWS(document.move_paragraph(id, 5), std::out_of_range);
    LLD_CHECK(document.number(id) == std::optional<std::string>("1.1"));
}
// [/snippet:tree-tests]

// [snippet:reference-tests]
// Proves: once deleted, an id finds nothing, has no number, cannot be
// deleted twice, and is not handed out again to the next new paragraph.
LLD_TEST(a_deleted_paragraph_cannot_be_found_and_its_id_is_not_reused) {
    Document document = two_sections();
    const ParagraphId id = document.add_paragraph(0, "text");
    document.remove_paragraph(id);
    LLD_CHECK(document.find(id) == nullptr);
    LLD_CHECK(!document.number(id).has_value());
    LLD_CHECK_THROWS(document.remove_paragraph(id), std::invalid_argument);
    LLD_CHECK(document.add_paragraph(0, "new") != id);
}

// Proves D4 and D5: a link and a comment on a deleted paragraph stay in
// the document and render as "a deleted paragraph". After the deletion,
// section A is empty and "source" is still 2.1.
LLD_TEST(links_and_comments_report_a_deleted_target) {
    Document document = two_sections();
    const ParagraphId target = document.add_paragraph(0, "target");
    const ParagraphId source = document.add_paragraph(1, "source");
    document.link(source, target);
    document.comment(target, "note");
    document.remove_paragraph(target);
    LLD_CHECK_EQ(document.render(), std::string("1 A\n"
                                                "2 B\n"
                                                "  2.1 source (see a deleted paragraph)\n"
                                                "comment on a deleted paragraph: note\n"));
}

// Proves: deleting a section removes its paragraphs' index entries (so
// find() returns null, not a dangling pointer), and the next section moves
// up to position 0, so "kept" is now 1.1. Only one section is left, so
// position 1 no longer exists.
LLD_TEST(removing_a_section_removes_its_paragraphs_from_the_index) {
    Document document = two_sections();
    const ParagraphId gone = document.add_paragraph(0, "gone");
    const ParagraphId kept = document.add_paragraph(1, "kept");
    document.remove_section(0);
    LLD_CHECK(document.find(gone) == nullptr);
    LLD_CHECK(document.number(kept) == std::optional<std::string>("1.1"));
    LLD_CHECK_THROWS(document.remove_section(1), std::out_of_range);
}

// Proves: a link to an id that was never issued (99), a link from a
// paragraph to itself, and a comment on an unknown id are all refused,
// and the refused links leave the paragraph with no link.
LLD_TEST(links_and_comments_need_an_existing_paragraph) {
    Document document = two_sections();
    const ParagraphId id = document.add_paragraph(0, "text");
    LLD_CHECK_THROWS(document.link(id, ParagraphId{99}), std::invalid_argument);
    LLD_CHECK_THROWS(document.link(id, id), std::invalid_argument);
    LLD_CHECK_THROWS(document.comment(ParagraphId{99}, "lost"), std::invalid_argument);
    LLD_CHECK(!document.find(id)->link().has_value());
}

// Proves the header's promise: moving a Document hands over its storage
// without moving any section or paragraph, so the address found before
// the move is still the paragraph's address in `moved`.
LLD_TEST(moving_the_document_keeps_every_reference_valid) {
    Document document = two_sections();
    const ParagraphId id = document.add_paragraph(1, "text");
    const doc::Paragraph* before = document.find(id);
    // After this line, `document` is only fit to be destroyed or assigned
    // to; the test does not use it again.
    Document moved = std::move(document);
    LLD_CHECK(moved.find(id) == before);
    LLD_CHECK_EQ(moved.find(id)->section().title(), std::string("B"));
}
// [/snippet:reference-tests]
