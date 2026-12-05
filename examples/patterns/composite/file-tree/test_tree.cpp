#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "before.hpp"
#include "lld_test.hpp"
#include "tree.hpp"

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, showing both values, if they are not equal. Both come from
// the site's small test header, lld_test.hpp.
// This test: home holds a.txt directly and docs holds b.txt, so the count
// is 2. It passes; it is here to show that file_count needs one way of
// counting for files and another for folders.
LLD_TEST(before_every_function_needs_a_loop_per_kind) {
    before::Folder home{"home", {{"a.txt", 1}}, {}};
    home.folders.push_back({"docs", {{"b.txt", 2}}, {}});
    // std::size_t{2} makes the expected value the same type as the result.
    LLD_CHECK_EQ(before::file_count(home), std::size_t{2});
}

// A folder added before a file is still listed after it.
// The expected text pins down the flaw: aaa/ was added first, yet the
// listing shows zzz.txt first, because files are always written before
// folders. ("\n" ends each line.)
LLD_TEST(before_the_order_of_entries_is_lost) {
    before::Folder home{"home", {}, {}};
    home.folders.push_back({"aaa", {}, {}});
    home.files.push_back({"zzz.txt", 1});
    LLD_CHECK_EQ(before::listing(home), std::string{"home/\n  zzz.txt (1 bytes)\n  aaa/\n"});
}
// [/snippet:before-tests]

// [snippet:tests]
// LLD_TEST(name) defines one test; LLD_CHECK(condition) fails if the
// condition is false; LLD_CHECK_EQ(actual, expected) fails if the two
// differ; LLD_CHECK_THROWS(expression, type) fails unless the expression
// throws that type of exception. They come from lld_test.hpp.
//
// static_assert is checked by the compiler, not when the tests run: if
// the condition is false, the file does not compile. These two prove that
// Node is abstract (it has pure virtual functions, so no plain Node can
// be made) and that a Folder can be neither copied nor moved.
static_assert(std::is_abstract_v<Node>);
static_assert(!std::is_copy_constructible_v<Folder> && !std::is_move_constructible_v<Folder>);

// One file directly in home and one inside docs. The same call,
// file_count, is made on the root folder, on a sub-folder, and on a file.
// find returns a Node*, so `->` calls through it without knowing the kind.
LLD_TEST(files_and_folders_are_counted_the_same_way) {
    Folder home{"home"};
    home.add_file("a.txt", 1);
    home.add_folder("docs").add_file("b.txt", 2);
    LLD_CHECK_EQ(home.file_count(), std::size_t{2});
    LLD_CHECK_EQ(home.find("docs")->file_count(), std::size_t{1});
    LLD_CHECK_EQ(home.find("a.txt")->file_count(), std::size_t{1});
}

// The same case as the before-test: folder aaa is added before file
// zzz.txt, and now the listing shows them in that order.
LLD_TEST(the_listing_keeps_the_order_of_entries) {
    Folder home{"home"};
    home.add_folder("aaa");
    home.add_file("zzz.txt", 1);
    std::string out;
    home.list(out, 0);
    LLD_CHECK_EQ(out, std::string{"home/\n  aaa/\n  zzz.txt (1 bytes)\n"});
}

// Three levels of nesting, built with chained calls. path() climbs from
// idea.txt through drafts and docs to home. The root has no parent.
LLD_TEST(paths_follow_the_parents) {
    Folder home{"home"};
    const File& idea = home.add_folder("docs").add_folder("drafts").add_file("idea.txt", 3);
    LLD_CHECK_EQ(idea.path(), std::string{"home/docs/drafts/idea.txt"});
    LLD_CHECK(home.parent() == nullptr);
}

// remove hands the file back with its parent cleared, and docs no longer
// counts it. Added to home, the same file now has the path
// home/report.txt. Removing a name that is not there gives back null.
LLD_TEST(a_removed_node_has_no_parent_and_can_be_added_elsewhere) {
    Folder home{"home"};
    Folder& docs = home.add_folder("docs");
    docs.add_file("report.txt", 10);
    std::unique_ptr<Node> report = docs.remove("report.txt");
    LLD_CHECK(report != nullptr);
    LLD_CHECK(report->parent() == nullptr);
    LLD_CHECK_EQ(docs.file_count(), std::size_t{0});
    home.add(std::move(report));
    LLD_CHECK_EQ(home.find("report.txt")->path(), std::string{"home/report.txt"});
    LLD_CHECK(docs.remove("missing") == nullptr);
}

// docs contains drafts; the test tries to put docs inside drafts. The
// std::unique_ptr<Folder> is first moved into a std::unique_ptr<Node>,
// the type add takes (ownership passes; docs is left empty). The add must
// throw, and afterwards as_node must still own docs, and drafts must
// still hold no files. Without the rvalue-reference parameter, the refused
// docs would have been destroyed, and drafts with it.
LLD_TEST(a_folder_cannot_be_put_inside_itself) {
    auto docs = std::make_unique<Folder>("docs");
    Folder& drafts = docs->add_folder("drafts");
    std::unique_ptr<Node> as_node = std::move(docs);
    LLD_CHECK_THROWS(drafts.add(std::move(as_node)), std::invalid_argument);
    LLD_CHECK(as_node != nullptr);  // the failed add left it with the caller
    LLD_CHECK_EQ(drafts.file_count(), std::size_t{0});
}

// Each refused call throws std::invalid_argument: a duplicate name, an
// empty name, a name with '/', and a null node (nullptr becomes an empty
// std::unique_ptr). The last check shows that the duplicate a.txt was not added.
LLD_TEST(names_must_be_usable_and_unique_in_a_folder) {
    Folder home{"home"};
    home.add_file("a.txt", 1);
    LLD_CHECK_THROWS(home.add_file("a.txt", 2), std::invalid_argument);
    LLD_CHECK_THROWS(home.add_folder(""), std::invalid_argument);
    LLD_CHECK_THROWS(home.add_folder("a/b"), std::invalid_argument);
    LLD_CHECK_THROWS(home.add(nullptr), std::invalid_argument);
    LLD_CHECK_EQ(home.file_count(), std::size_t{1});
}
// [/snippet:tests]
