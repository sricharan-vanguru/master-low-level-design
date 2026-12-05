#include <iostream>
#include <stdexcept>
#include <vector>

#include "before.hpp"
#include "gallery.hpp"
#include "memory_store.hpp"

namespace {

MemoryStore make_disk() {
    MemoryStore disk;
    disk.add("beach.png", {4, 3}, 200);
    disk.add("forest.png", {3, 3}, 60);
    disk.add("city.png", {2, 2}, 120);
    return disk;
}

}  // namespace

int main() {
    const std::vector<CatalogueEntry> catalogue{
        {"beach.png", {4, 3}}, {"forest.png", {3, 3}}, {"city.png", {2, 2}}, {"lost.png", {5, 5}}};

    {
        // [snippet:before-usage]
        // make_disk() (above) puts beach.png, forest.png, and city.png on a
        // fake disk. The catalogue also lists lost.png, which is not there.
        MemoryStore disk = make_disk();
        try {
            // Loads beach, forest, and city, then throws on lost.png. The
            // vector is never finished, so `images` is never used.
            const auto images = before::open_gallery(catalogue, disk);
        } catch (const std::runtime_error& error) {
            // error.what() is the message the store threw. disk.loads() is
            // 4: three loads that worked, and the one that failed.
            std::cout << "before: " << error.what() << " after " << disk.loads() << " loads\n";
        }
        // [/snippet:before-usage]
    }

    // [snippet:usage]
    // The disk is declared before the gallery, so it is destroyed after
    // it: every proxy borrows the disk and must not outlive it.
    MemoryStore disk = make_disk();
    // Four proxies, one per catalogue entry, in catalogue order:
    // images[0] beach, [1] forest, [2] city, [3] lost. Nothing is loaded.
    const auto images = open_gallery(catalogue, disk);
    // The list reads only names and sizes, which the proxies answer from
    // the catalogue, so the count printed next is still 0.
    std::cout << listing(images);
    std::cout << "loads: " << disk.loads() << "\n";

    // *images[0] turns the std::unique_ptr<Image> into the Image it points
    // to, which is what average_grey takes. The first call loads beach.png;
    // the second finds it already loaded. The count goes from 0 to 1.
    std::cout << "beach.png average grey: " << average_grey(*images[0]) << "\n";
    std::cout << "beach.png average grey: " << average_grey(*images[0]) << "\n";
    std::cout << "loads: " << disk.loads() << "\n";

    // lost.png is in the catalogue but not on the disk, so its load throws
    // (count 2). The print inside `try` is skipped, the error is reported,
    // and that one proxy stays unloaded. The rest of the gallery still works.
    try {
        const int grey = average_grey(*images[3]);
        std::cout << "lost.png average grey: " << grey << "\n";
    } catch (const std::runtime_error& error) {
        std::cout << "could not open lost.png: " << error.what() << "\n";
    }
    // city.png loads now, for the first time: the count ends at 3.
    std::cout << "city.png average grey: " << average_grey(*images[2]) << "\n";
    std::cout << "loads: " << disk.loads() << "\n";
    // [/snippet:usage]
}
