#include <filesystem>
#include <memory>

#include "file_storage.hpp"
#include "lld_test.hpp"
#include "memory_storage.hpp"
#include "repositories.hpp"

namespace {

domain::CourseCode code(std::string_view text) { return *domain::CourseCode::parse(text); }
domain::StudentId student(std::string_view text) { return *domain::StudentId::parse(text); }

}  // namespace

// [snippet:contract]
// What every Storage must do, written once and run against both.
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_EQ(actual, expected) compares
// with == and prints both values when they differ. They come from the
// site's small test header, lld_test.hpp. code("CS101") and student("S1"),
// defined above this region, turn text known to be valid into ids.
namespace {

// Takes the storage by reference to the interface, so the same checks run
// unchanged on any adapter. Expects an empty storage.
void check_storage_contract(store::Storage& storage) {
    {  // a unit of work sees its own changes before it commits
        const std::unique_ptr<store::UnitOfWork> work = storage.begin();
        work->courses().add(domain::Course{code("CS101"), "Software Design", 2});
        LLD_CHECK(work->courses().find(code("CS101")).has_value());
    }  // ended without commit
    // A fresh unit of work, used for one line and then destroyed.
    LLD_CHECK(!storage.begin()->courses().find(code("CS101")).has_value());  // nothing kept

    {  // commit keeps changes to both repositories
        const std::unique_ptr<store::UnitOfWork> work = storage.begin();
        domain::Course course{code("CS101"), "Software Design", 2};
        course.enroll(student("S1"));
        course.take_events();  // events are not stored; clear them as the registry does
        domain::StudentLoad load{student("S1")};
        load.join(code("CS101"));
        work->courses().add(course);
        work->loads().add(load);
        work->commit();
    }  // destroyed after the commit: what was kept stays kept
    // A later unit of work sees both committed aggregates.
    const std::unique_ptr<store::UnitOfWork> later = storage.begin();
    const std::optional<domain::Course> course = later->courses().find(code("CS101"));
    const std::optional<domain::StudentLoad> load = later->loads().find(student("S1"));
    LLD_CHECK(course.has_value() && course->contains(student("S1")));
    LLD_CHECK(load.has_value() && load->courses().count(code("CS101")) == 1);

    // find hands out copies: changing one changes nothing stored
    std::optional<domain::Course> copy = later->courses().find(code("CS101"));
    // -> on an optional reaches the course inside it (the test knows it is
    // there). enroll's result is not needed.
    copy->enroll(student("S2"));
    LLD_CHECK_EQ(later->courses().find(code("CS101"))->seated().size(), std::size_t{1});
}

}  // namespace

// The contract on each adapter. Each test makes its own empty storage.
LLD_TEST(memory_storage_keeps_the_contract) {
    adapters::MemoryStorage storage;
    check_storage_contract(storage);
}

LLD_TEST(file_storage_keeps_the_contract) {
    const std::filesystem::path path = "contract_store.txt";
    std::filesystem::remove(path);  // start with no file, so the storage is empty
    // The block ends the storage before the file is removed below.
    {
        adapters::FileStorage storage{path};
        check_storage_contract(storage);
    }
    std::filesystem::remove(path);
}
// [/snippet:contract]
