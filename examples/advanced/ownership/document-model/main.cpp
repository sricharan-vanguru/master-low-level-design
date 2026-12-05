#include "document.hpp"

#include <iostream>

// [snippet:main]
// Builds a two-section document, then shows the three things the page is
// about: the starting tree, a move (same object, new number), and a
// deletion (links and comments report it instead of dangling).
int main() {
    doc::Document document;
    document.add_section("Introduction");  // section 0, shown as 1
    document.add_section("Design");        // section 1, shown as 2

    // The program keeps ids, not pointers, to refer to paragraphs later.
    const doc::ParagraphId goal = document.add_paragraph(0, "What the tool must do.");   // 1.1
    const doc::ParagraphId scope = document.add_paragraph(0, "What it will not do.");    // 1.2
    const doc::ParagraphId classes = document.add_paragraph(1, "The main classes.");     // 2.1
    document.link(classes, goal);  // 2.1 says "see" whatever number goal has
    document.comment(scope, "Too vague; list the cases.");
    document.comment(goal, "Agreed.");
    std::cout << document.render() << '\n';

    // The paragraph keeps its id and its address; its number changes.
    // `before` is kept across a change only to compare addresses, which
    // the borrowing rule would not allow in ordinary code.
    const doc::Paragraph* before = document.find(goal);
    document.move_paragraph(goal, 1);
    // find(goal) is called again after the change, so it is a fresh borrow.
    std::cout << "moved: " << (document.find(goal) == before ? "same object" : "new object")
              << ", now in " << document.find(goal)->section().title() << '\n';
    std::cout << document.render() << '\n';

    // Comments and links refer by id, so deleting a paragraph cannot leave
    // them pointing at freed memory. They report the deletion instead.
    document.remove_paragraph(goal);
    std::cout << "deleted: find returns " << (document.find(goal) == nullptr ? "null" : "a paragraph")
              << '\n';
    std::cout << document.render();
}
// [/snippet:main]
