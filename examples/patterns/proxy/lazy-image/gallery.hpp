#pragma once

#include <memory>
#include <string>
#include <vector>

#include "image.hpp"

// [snippet:gallery]
// The client: works with any Image, real or proxy.
// These functions use only the Image interface, so they are the same code
// whether the vector holds Bitmaps or LazyImages.

// One line per image, "name WIDTHxHEIGHT", for example "beach.png 4x3".
// It reads only name() and size(), so it never makes a proxy load.
std::string listing(const std::vector<std::unique_ptr<Image>>& images);  // names and sizes
// The mean of the image's pixel bytes, rounded down. It reads pixels(),
// so a proxy loads here, and a failed load throws out of this function.
int average_grey(const Image& image);  // needs the pixels

// Makes one LazyImage per catalogue entry, in order. Every proxy borrows
// `store`, so the store must outlive the returned images.
std::vector<std::unique_ptr<Image>> open_gallery(const std::vector<CatalogueEntry>& catalogue,
                                                  ImageStore& store);  // loads nothing
// [/snippet:gallery]
