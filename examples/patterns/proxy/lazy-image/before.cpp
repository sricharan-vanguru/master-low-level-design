#include "before.hpp"

namespace before {

// [snippet:before-impl]
// Opens the gallery the eager way: asks the store to load every image in
// the catalogue, in order, and returns them all, owned by the vector. The
// catalogue is only read (const reference); the store is borrowed for the
// length of the call. Whatever load() throws passes straight out.
std::vector<std::unique_ptr<Image>> open_gallery(const std::vector<CatalogueEntry>& catalogue,
                                                  ImageStore& store) {
    std::vector<std::unique_ptr<Image>> images;
    for (const CatalogueEntry& entry : catalogue) {
        // load() returns a temporary std::unique_ptr, so push_back moves it
        // into the vector with no std::move needed. This is the slow step,
        // done once per entry before anything can be shown.
        // If it throws, the loop stops, `images` is destroyed on the way
        // out (freeing the images already loaded), and the caller gets the
        // exception instead of a gallery.
        images.push_back(store.load(entry.name));
    }
    return images;  // the vector is moved out to the caller, not copied
}
// [/snippet:before-impl]

}  // namespace before
