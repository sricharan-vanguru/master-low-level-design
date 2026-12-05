#include "lazy_image.hpp"

#include <stdexcept>
#include <utility>

LazyImage::LazyImage(CatalogueEntry entry, ImageStore& store) : entry_{std::move(entry)}, store_{&store} {}

// [snippet:proxy-impl]
// The only function that needs the real image: make sure it is loaded,
// then pass the request on to it. The span returned points into the
// pixels owned by real_, so it is valid until unload() or the proxy's end.
std::span<const std::uint8_t> LazyImage::pixels() const { return real().pixels(); }

// Returns the real image, loading it on the first call. Throws
// std::runtime_error if the store returns null or an image whose size is
// not the catalogue's; anything the store's load() throws passes through.
// If it throws, real_ is left exactly as it was: still null.
const Image& LazyImage::real() const {
    // A std::unique_ptr converts to false when it is null, so this reads
    // "if nothing is loaded yet". When an image is loaded, skip to return.
    if (!real_) {
        // Load into a local first, not straight into real_. If the load or
        // either check below throws, real_ has not been touched, and the
        // local `image` frees whatever was loaded as the exception leaves.
        // store_ is a pointer, so -> calls through it.
        std::unique_ptr<Image> image = store_->load(entry_.name);  // may throw: stay unloaded
        // ImageStore promises never to return null, but the proxy checks
        // anyway, so a broken store gives an error, not a crash below.
        if (!image) {
            throw std::runtime_error{"the store returned no image for " + entry_.name};
        }
        // The list already showed entry_.size, so a file of another size
        // is refused. `!=` compares width and height (Size has a defaulted
        // ==, and C++20 builds != from it).
        if (image->size() != entry_.size) {
            throw std::runtime_error{entry_.name + " is not the size the catalogue says"};
        }
        // Everything passed: hand ownership from the local to the member.
        // std::move is needed because a unique_ptr cannot be copied; after
        // this, `image` is null and real_ owns the loaded image.
        real_ = std::move(image);
    }
    // *real_ is the Image that real_ points to; return a reference to it.
    return *real_;
}
// [/snippet:proxy-impl]
