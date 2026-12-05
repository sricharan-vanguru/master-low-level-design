#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "lld_test.hpp"
#include "memory_storage.hpp"
#include "registry.hpp"

// [snippet:registry-tests]
// LLD_TEST, LLD_CHECK, LLD_CHECK_EQ and LLD_CHECK_THROWS come from
// lld_test.hpp; LLD_CHECK_THROWS(expression, type) fails unless the
// expression throws that type. std::ostringstream is a stream that writes
// into a string, read back with str().
namespace {

// A storage whose commits fail, wrapped around a real one. Reads and
// adds go to the real storage's unit of work; commit throws instead.
class FailingStorage final : public store::Storage {
public:
    explicit FailingStorage(store::Storage& real) : real_{&real} {}

    // Wraps the real storage's new unit of work in a FailingWork, which
    // takes ownership of it.
    std::unique_ptr<store::UnitOfWork> begin() override {
        return std::make_unique<FailingWork>(real_->begin());
    }

private:
    class FailingWork final : public store::UnitOfWork {
    public:
        explicit FailingWork(std::unique_ptr<store::UnitOfWork> real) : real_{std::move(real)} {}
        store::CourseRepository& courses() override { return real_->courses(); }
        store::LoadRepository& loads() override { return real_->loads(); }
        // Never calls the real commit, so the real unit of work is destroyed
        // with its changes uncommitted, which keeps nothing.
        void commit() override { throw std::runtime_error{"disk full"}; }

    private:
        std::unique_ptr<store::UnitOfWork> real_;
    };

    store::Storage* real_;  // non-owning, never null
};

}  // namespace

// Setup: a memory store with CS101 (2 seats), S1, S2, and S2 seated, made
// through an ordinary registry. A second registry uses the same data
// through FailingStorage.
// Proves: when commit fails, enroll throws, prints no notification, and S1
// still has no courses; and refusals never reach commit at all.
LLD_TEST(a_failed_commit_publishes_nothing_and_keeps_nothing) {
    adapters::MemoryStorage memory;
    std::ostringstream ignored;
    app::Registry setup{memory, ignored};
    setup.add_course("CS101", 2, "Software Design");
    setup.add_student("S1");
    setup.add_student("S2");
    setup.enroll("S2", "CS101");

    FailingStorage failing{memory};
    std::ostringstream out;
    app::Registry registry{failing, out};
    LLD_CHECK_THROWS(registry.enroll("S1", "CS101"), std::runtime_error);
    LLD_CHECK(out.str().empty());  // nobody was told
    // Read through the ordinary registry: the stored load is unchanged.
    LLD_CHECK_EQ(setup.load("S1"), std::string{"ok: S1 has 0 of 3 courses: (none)"});

    // A refusal never commits, so even this storage does not fail it:
    // neither one refused before the domain decides, nor one it refuses.
    LLD_CHECK_EQ(registry.enroll("S9", "CS101"), std::string{"refused: no student S9"});
    LLD_CHECK_EQ(registry.enroll("S2", "CS101"), std::string{"refused: S2 is already in CS101"});
}

// Setup: CS101 with one seat, S1 and S2, on a memory store. Proves: the
// unchanged registry gives the expected replies and notifications with no
// file at all, including S2's promotion when S1 drops.
LLD_TEST(the_registry_works_the_same_on_any_storage) {
    adapters::MemoryStorage memory;
    std::ostringstream out;
    app::Registry registry{memory, out};
    registry.add_course("CS101", 1, "Software Design");
    registry.add_student("S1");
    registry.add_student("S2");
    LLD_CHECK_EQ(registry.enroll("S1", "CS101"), std::string{"ok: S1 enrolled in CS101"});
    LLD_CHECK_EQ(registry.enroll("S2", "CS101"),
                 std::string{"ok: S2 waitlisted for CS101 (position 1)"});
    LLD_CHECK_EQ(registry.drop("S1", "CS101"), std::string{"ok: S1 left CS101"});
    LLD_CHECK_EQ(out.str(), std::string{"notify S1: you have a seat in CS101\n"
                                        "notify S2: you are number 1 on the waitlist for CS101\n"
                                        "notify S2: a seat opened; you are enrolled in CS101\n"});
}
// [/snippet:registry-tests]
