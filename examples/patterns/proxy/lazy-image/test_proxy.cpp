#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "before.hpp"
#include "gallery.hpp"
#include "lazy_image.hpp"
#include "lld_test.hpp"
#include "memory_store.hpp"

namespace {

const std::vector<CatalogueEntry> catalogue{{"a.png", {2, 2}}, {"b.png", {3, 1}}, {"c.png", {1, 1}}};

MemoryStore make_disk() {
    MemoryStore disk;
    disk.add("a.png", {2, 2}, 10);
    disk.add("b.png", {3, 1}, 20);
    disk.add("c.png", {1, 1}, 30);
    return disk;
}

}  // namespace

// [snippet:before-tests]
// LLD_TEST(name) defines one test. LLD_CHECK_EQ(actual, expected) records
// a failure, and prints both values, if they are not equal.
// LLD_CHECK_THROWS(expression, type) fails unless the expression throws
// that type of exception. They come from the site's small test header,
// lld_test.hpp.
// `catalogue` and make_disk() are defined above this snippet: a catalogue
// of a.png (2x2), b.png (3x1), and c.png (1x1), and a fake disk that holds
// all three, with grey levels 10, 20, and 30.

// Just opening the before-version gallery costs one load per image: 3.
LLD_TEST(before_every_image_is_loaded_to_show_the_list) {
    MemoryStore disk = make_disk();
    const auto images = before::open_gallery(catalogue, disk);
    LLD_CHECK_EQ(disk.loads(), 3);
}

// A catalogue with one entry the disk does not have: the whole
// open_gallery call throws, so no gallery is returned at all.
LLD_TEST(before_one_missing_file_stops_the_whole_gallery) {
    MemoryStore disk = make_disk();
    std::vector<CatalogueEntry> with_missing = catalogue;  // a copy we can add to
    with_missing.push_back({"lost.png", {1, 1}});
    LLD_CHECK_THROWS(before::open_gallery(with_missing, disk), std::runtime_error);
}
// [/snippet:before-tests]

// [snippet:tests]
// Checked when the test file is compiled, not when it runs: the build
// fails unless LazyImage derives from Image, so it can go anywhere an
// Image can.
static_assert(std::is_base_of_v<Image, LazyImage>);

// FR-1: the list shows every name and size, and the disk is never used.
LLD_TEST(the_list_needs_no_loads) {
    MemoryStore disk = make_disk();
    const auto images = open_gallery(catalogue, disk);
    LLD_CHECK_EQ(listing(images), std::string{"a.png 2x2\nb.png 3x1\nc.png 1x1\n"});
    LLD_CHECK_EQ(disk.loads(), 0);
}

// The same client functions, run on real Bitmaps (eager) and on proxies
// (lazy), give the same list and the same average grey for b.png.
LLD_TEST(the_client_cannot_tell_a_proxy_from_the_real_image) {
    MemoryStore disk = make_disk();
    const auto eager = before::open_gallery(catalogue, disk);  // loads all three
    const auto lazy = open_gallery(catalogue, disk);            // loads nothing
    LLD_CHECK_EQ(listing(lazy), listing(eager));
    LLD_CHECK_EQ(average_grey(*lazy[1]), average_grey(*eager[1]));
}

// FR-2: reading the pixels twice costs one load. A LazyImage is made
// directly here, not through open_gallery, so the test can call loaded(),
// which is not part of Image. It is even const: pixels() and loaded() are
// const functions, and the load goes into the mutable real_.
LLD_TEST(the_pixels_are_loaded_once) {
    MemoryStore disk = make_disk();
    // {"a.png", {2, 2}} builds the CatalogueEntry in place.
    const LazyImage image{{"a.png", {2, 2}}, disk};
    LLD_CHECK(!image.loaded());
    LLD_CHECK_EQ(average_grey(image), 10);
    LLD_CHECK_EQ(average_grey(image), 10);
    LLD_CHECK(image.loaded());
    LLD_CHECK_EQ(disk.loads(), 1);
}

// FR-4: after unload(), the proxy is empty again, and the next use loads
// a second time. Not const this time, because unload() changes the proxy.
LLD_TEST(unload_frees_the_pixels_and_the_next_use_loads_again) {
    MemoryStore disk = make_disk();
    LazyImage image{{"a.png", {2, 2}}, disk};
    LLD_CHECK_EQ(average_grey(image), 10);
    image.unload();
    LLD_CHECK(!image.loaded());
    LLD_CHECK_EQ(average_grey(image), 10);
    LLD_CHECK_EQ(disk.loads(), 2);
}

// FR-3: the disk starts empty, so the first load throws (load 1) and the
// proxy stays unloaded. Once the file is added, the next use loads it
// (load 2) and works: a failure is not remembered.
LLD_TEST(a_failed_load_leaves_the_proxy_unloaded_and_is_tried_again) {
    MemoryStore disk;  // empty: late.png is not there yet
    const LazyImage image{{"late.png", {1, 1}}, disk};
    LLD_CHECK_THROWS(image.pixels(), std::runtime_error);
    LLD_CHECK(!image.loaded());
    disk.add("late.png", {1, 1}, 99);  // the file arrives
    LLD_CHECK_EQ(average_grey(image), 99);
    LLD_CHECK_EQ(disk.loads(), 2);
}

// The disk's a.png is 2x2, but this catalogue entry says 4x4. The load
// works, the size check throws, and the proxy keeps reporting the 4x4 the
// list already showed, rather than switching to the file's size.
LLD_TEST(an_image_that_disagrees_with_the_catalogue_is_refused) {
    MemoryStore disk = make_disk();
    const LazyImage image{{"a.png", {4, 4}}, disk};  // the catalogue is wrong
    LLD_CHECK_THROWS(image.pixels(), std::runtime_error);
    LLD_CHECK(!image.loaded());
    LLD_CHECK_EQ(image.size().width, 4);  // what the list showed
}

// The real subject guards itself too: a 2x2 Bitmap needs 4 pixels, and
// std::vector<std::uint8_t>(3, 0) gives it only 3 (three bytes of 0).
LLD_TEST(a_bitmap_checks_its_pixels) {
    LLD_CHECK_THROWS(Bitmap("x.png", Size{2, 2}, std::vector<std::uint8_t>(3, 0)), std::invalid_argument);
}
// [/snippet:tests]
