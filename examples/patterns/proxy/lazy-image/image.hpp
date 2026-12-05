#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

struct Size {
    int width = 0;
    int height = 0;
    bool operator==(const Size&) const = default;
};

// [snippet:image]
// The subject: what the gallery needs from any image. It is an interface:
// every function is pure virtual (`= 0`), so Image says what an image can
// answer and leaves how to each class that derives from it. Client code
// holds an Image by reference or through a std::unique_ptr<Image>, and
// never knows which kind of image is behind it.
class Image {
public:
    Image() = default;
    // Copying is switched off (= delete). Copying through a base class
    // would copy only the Image part of a Bitmap or LazyImage ("slicing"),
    // and an image may hold a lot of pixels. Declaring these also means no
    // move is generated, so images stay where they are made and are passed
    // around by pointer or reference.
    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    // Virtual, so that deleting a Bitmap or LazyImage through a
    // std::unique_ptr<Image> runs the right destructor.
    virtual ~Image() = default;

    // The name is returned by const reference: no copy, and it stays valid
    // as long as the image object itself.
    virtual const std::string& name() const = 0;
    virtual Size size() const = 0;
    // std::span is a view: a pointer and a length into bytes that someone
    // else owns. It does not copy the pixels, and it is only valid while
    // the image keeps them.
    virtual std::span<const std::uint8_t> pixels() const = 0;  // one grey byte per pixel
};

// The real subject: an image with its pixels in memory. `final` means no
// class can derive from Bitmap. The pixels are stored row by row, one byte
// each, so a width x height image holds exactly width * height bytes.
class Bitmap final : public Image {
public:
    // The arguments are taken by value and moved into the members, so a
    // caller that passes a temporary vector pays no copy. Throws
    // std::invalid_argument unless width and height are both positive and
    // the vector holds exactly width * height pixels.
    Bitmap(std::string name, Size size, std::vector<std::uint8_t> pixels);  // throws if they disagree

    const std::string& name() const override { return name_; }
    Size size() const override { return size_; }
    std::span<const std::uint8_t> pixels() const override { return pixels_; }

private:
    std::string name_;
    Size size_;
    std::vector<std::uint8_t> pixels_;
};
// [/snippet:image]

// [snippet:store]
// Where images are loaded from: the disk in the app, a fake in tests.
// Loading is the slow, memory-hungry step the proxy exists to put off.
class ImageStore {
public:
    virtual ~ImageStore() = default;
    // Makes a new image and hands it over: the std::unique_ptr<Image> means
    // the caller owns the result from now on, and it is freed when that
    // pointer is destroyed or reset. Throws if the image is missing or
    // damaged; never returns null.
    virtual std::unique_ptr<Image> load(const std::string& name) = 0;
};

// One line of the catalogue, which is read when the gallery opens. It is
// cheap: just a name and a size, with no pixels. This is all the list
// view needs.
struct CatalogueEntry {
    std::string name;
    Size size;
};
// [/snippet:store]
