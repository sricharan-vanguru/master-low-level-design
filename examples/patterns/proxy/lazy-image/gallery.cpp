#include "gallery.hpp"

#include <cstdint>

#include "lazy_image.hpp"

std::string listing(const std::vector<std::unique_ptr<Image>>& images) {
    std::string out;
    for (const auto& image : images) {
        const Size size = image->size();
        out += image->name() + " " + std::to_string(size.width) + "x" + std::to_string(size.height) + "\n";
    }
    return out;
}

int average_grey(const Image& image) {
    long total = 0;
    const auto pixels = image.pixels();
    for (const std::uint8_t pixel : pixels) {
        total += pixel;
    }
    return static_cast<int>(total / static_cast<long>(pixels.size()));
}

// [snippet:open-gallery]
// The same signature as the before-version, so its callers do not change.
// The only difference is the line inside the loop: it makes a proxy
// instead of loading. Making a proxy touches no file, so this cannot fail
// because an image is missing.
std::vector<std::unique_ptr<Image>> open_gallery(const std::vector<CatalogueEntry>& catalogue,
                                                  ImageStore& store) {
    std::vector<std::unique_ptr<Image>> images;
    for (const CatalogueEntry& entry : catalogue) {
        // std::make_unique<LazyImage>(entry, store) creates a LazyImage on
        // the heap, copying the entry into it and passing the store by
        // reference. The std::unique_ptr<LazyImage> it returns converts to
        // a std::unique_ptr<Image> as it goes into the vector: a LazyImage
        // is an Image, and the vector now owns it.
        images.push_back(std::make_unique<LazyImage>(entry, store));
    }
    return images;
}
// [/snippet:open-gallery]
