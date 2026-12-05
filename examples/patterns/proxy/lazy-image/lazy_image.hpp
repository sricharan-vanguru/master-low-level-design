#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include "image.hpp"

// [snippet:proxy]
// A proxy that stands in for an image and loads it only when its pixels
// are first needed. The name and size come from the catalogue.
// It derives from Image, the same interface as the real Bitmap, so any
// code written for Image accepts a LazyImage without knowing it is one.
// Making one is cheap and cannot fail on a missing file: nothing is read
// until pixels() is called.
class LazyImage final : public Image {
public:
    // Keeps its own copy of the catalogue entry (taken by value, then moved
    // in), and remembers which store to load from. Loads nothing.
    LazyImage(CatalogueEntry entry, ImageStore& store);

    // These two answer from the copied catalogue entry, so they never
    // touch the store, even for a file that is missing.
    const std::string& name() const override { return entry_.name; }
    Size size() const override { return entry_.size; }  // never loads
    // Loads the real image the first time, then reuses it. Throws if the
    // load fails or the file's size disagrees with the catalogue; after a
    // throw the proxy is still unloaded, and the next call tries again.
    std::span<const std::uint8_t> pixels() const override;  // loads on first use

    // Not part of Image: only code that knows it holds a LazyImage (a
    // memory manager, or a test) can ask this or call unload().
    bool loaded() const { return real_ != nullptr; }
    // Frees the pixels; they are loaded again if needed. Any span from
    // pixels() dangles after this.
    // reset() destroys the image real_ owns and leaves real_ null. It is
    // not const: it needs a LazyImage the caller may change.
    void unload() { real_.reset(); }

private:
    // The loaded image, loading it first if real_ is still null.
    const Image& real() const;

    CatalogueEntry entry_;  // the proxy's own copy: name and expected size
    // A plain pointer here means "borrowed": the proxy uses the store but
    // never deletes it.
    ImageStore* store_;  // borrowed: must outlive the proxy
    // The real subject, once loaded. std::unique_ptr: the proxy is its only
    // owner and frees it when the proxy is destroyed or unloads. `mutable`
    // lets the const pixels() fill it in; the page explains why that is
    // allowed here.
    mutable std::unique_ptr<Image> real_;  // owned; null until first needed
};
// [/snippet:proxy]
