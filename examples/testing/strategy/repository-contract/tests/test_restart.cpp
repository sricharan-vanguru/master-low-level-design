// The service and the real file store together, across a restart: the
// one thing neither the unit tests nor the acceptance tests can check.

#include "service.hpp"
#include "store.hpp"
#include "support.hpp"

#include <lld_test.hpp>

#include <vector>

using namespace std::chrono_literals;
using lockers::DropOffService;
using lockers::FileStore;
using lockers::Size;
using lockers::testing::ListCodes;
using lockers::testing::ManualClock;
using lockers::testing::outcome;
using lockers::testing::TempFile;

namespace {
const std::vector<lockers::Compartment> bank{{1, Size::small}, {2, Size::medium}};
}

// [snippet:integration-test]
// The bank here has two compartments: 1 small and 2 medium. The file,
// clock, and codes are made outside the braces, so they last across the
// "restart"; the store and service inside the braces do not.
LLD_TEST(a_parcel_dropped_off_before_a_restart_can_be_picked_up_after_it) {
    const TempFile file;
    ManualClock clock{1000min};
    ListCodes codes{{"AAAAAA", "BBBBBB", "CCCCCC"}};
    {  // the locker before the restart
        FileStore store(file.path());
        DropOffService service(bank, store, clock, codes);
        static_cast<void>(service.drop_off(Size::small));   // AAAAAA in 1
        static_cast<void>(service.drop_off(Size::medium));  // BBBBBB in 2
    }  // the locker restarts

    // A new store reads the file back, and a new service uses it.
    FileStore store(file.path());
    DropOffService service(bank, store, clock, codes);
    LLD_CHECK_EQ(outcome(service.drop_off(Size::small)), "no space");  // both still taken
    LLD_CHECK_EQ(outcome(service.pick_up("BBBBBB")), "opens 2");
    clock.advance(72h);  // minute 5320: AAAAAA's deadline, so it has expired
    LLD_CHECK_EQ(service.release_expired(), 1);  // only AAAAAA was left to release
    // Read the file once more, with a third store: the release was saved.
    LLD_CHECK(FileStore(file.path()).all().empty());
}
// [/snippet:integration-test]
