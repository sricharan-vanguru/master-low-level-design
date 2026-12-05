#pragma once

#include <memory>
#include <vector>

#include "image.hpp"

namespace before {

// [snippet:before]
// Loads every image in the catalogue when the gallery opens.
std::vector<std::unique_ptr<Image>> open_gallery(const std::vector<CatalogueEntry>& catalogue,
                                                  ImageStore& store);
// [/snippet:before]

}  // namespace before
