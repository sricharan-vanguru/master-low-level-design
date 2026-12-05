#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

#include "file_storage.hpp"
#include "lld_test.hpp"

namespace {

domain::CourseCode code(std::string_view text) { return *domain::CourseCode::parse(text); }
domain::StudentId student(std::string_view text) { return *domain::StudentId::parse(text); }

void write_file(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out{path, std::ios::trunc};
    out << text;
}

}  // namespace

// [snippet:file-tests]
// LLD_TEST, LLD_CHECK, LLD_CHECK_EQ and LLD_CHECK_THROWS come from
// lld_test.hpp; LLD_CHECK_THROWS(expression, type) fails unless the
// expression throws that type. Helpers defined above this region: code and
// student make ids from valid text; write_file(path, text) writes a file.
// Each test that makes a file uses its own name and removes it at the end.

// Setup: one storage commits CS101 (1 seat) with S1 seated and S2 waiting,
// then is destroyed. Proves: a second storage on the same file finds the
// course with the same title, capacity, seat, and waitlist.
LLD_TEST(what_one_storage_writes_the_next_one_reads) {
    const std::filesystem::path path = "round_trip_store.txt";
    std::filesystem::remove(path);
    {
        adapters::FileStorage first{path};
        const std::unique_ptr<store::UnitOfWork> work = first.begin();
        domain::Course course{code("CS101"), "Software Design", 1};
        course.enroll(student("S1"));
        course.enroll(student("S2"));
        course.take_events();
        work->courses().add(course);
        work->commit();
    }  // the first storage is gone; only the file is left
    adapters::FileStorage second{path};
    const std::optional<domain::Course> course = second.begin()->courses().find(code("CS101"));
    LLD_CHECK(course.has_value());
    LLD_CHECK_EQ(course->title(), std::string{"Software Design"});
    LLD_CHECK_EQ(course->capacity(), 1);
    LLD_CHECK(course->seated().size() == 1 && course->seated().front() == student("S1"));
    LLD_CHECK(course->waitlist().size() == 1 && course->waitlist().front() == student("S2"));
    std::filesystem::remove(path);
}

// Setup: a file written by hand, with S2 and S3 waiting in that order.
// Proves: the reader keeps the waitlist order and leaves no events behind.
LLD_TEST(a_stored_file_is_read_back_through_the_roots) {
    const std::filesystem::path path = "restart_store.txt";
    write_file(path,
               "course CS101 1 Software Design\nseated S1\nwaiting S2 S3\nload S2 CS101\n");
    adapters::FileStorage storage{path};
    const std::unique_ptr<store::UnitOfWork> work = storage.begin();
    std::optional<domain::Course> course = work->courses().find(code("CS101"));
    LLD_CHECK(course.has_value());
    LLD_CHECK_EQ(course->title(), std::string{"Software Design"});
    LLD_CHECK(course->waitlist().front() == student("S2"));  // order kept
    LLD_CHECK(course->take_events().empty());                // rebuilding is not news
    std::filesystem::remove(path);
}

// Setup: a one-seat course whose file lists two seated students.
// Proves: the constructor throws, and the message names line 2. S2 is the
// one refused: replaying enroll puts S2 on the waitlist, not in a seat.
LLD_TEST(a_file_that_breaks_a_rule_is_refused_with_its_line) {
    const std::filesystem::path path = "broken_store.txt";
    write_file(path, "course CS101 1 Software Design\nseated S1 S2\n");  // two in one seat
    // try/catch keeps the message so the test can check its exact text.
    // If nothing were thrown, `message` would stay empty and the check
    // below would fail.
    std::string message;
    try {
        adapters::FileStorage storage{path};
    } catch (const std::runtime_error& error) {
        message = error.what();
    }
    LLD_CHECK_EQ(message, std::string{"line 2: breaks the course's rules"});
    std::filesystem::remove(path);
}

// Setup: a store whose directory does not exist. The constructor finds no
// file and starts empty, but no file can be written there.
// Proves: commit throws std::runtime_error ("cannot write ..."), and a new
// unit of work still finds no CS101, so the failed commit kept nothing.
LLD_TEST(a_failed_write_keeps_nothing) {
    adapters::FileStorage storage{"no_such_directory/store.txt"};
    const std::unique_ptr<store::UnitOfWork> work = storage.begin();
    work->courses().add(domain::Course{code("CS101"), "Software Design", 2});
    LLD_CHECK_THROWS(work->commit(), std::runtime_error);
    LLD_CHECK(!storage.begin()->courses().find(code("CS101")).has_value());
}
// [/snippet:file-tests]
