#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>

#include "image.hpp"

// [snippet:memory-store]
// A stand-in for the disk: makes images filled with one grey level,
// and counts every load it is asked for, including those that fail.
// Tests read loads() to prove how many times the disk was used.
class MemoryStore final : public ImageStore {
public:
    // Puts an image "on the disk". Adding a name that is already there
    // replaces the old entry.
    void add(const std::string& name, Size size, std::uint8_t grey);

    // `override` asks the compiler to check that this really replaces
    // ImageStore::load. It adds one to loads() first, then throws
    // std::runtime_error if no image has that name; otherwise it returns a
    // new Bitmap of the stored size with every pixel set to the grey level.
    // Each call makes fresh pixels: nothing is cached here.
    std::unique_ptr<Image> load(const std::string& name) override;
    int loads() const { return loads_; }

private:
    // What is kept for each name: only the recipe (size and grey level),
    // not the pixels themselves.
    struct Stored {
        Size size;
        std::uint8_t grey;
    };
    std::map<std::string, Stored> images_;  // name -> recipe, looked up by name
    int loads_ = 0;                          // every load() call, failed or not
};
// [/snippet:memory-store]
