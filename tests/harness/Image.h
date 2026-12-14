#pragma once

#include <kerf/render/pipeline/PixelData.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>


namespace kerf::test {

using Pixel = std::array<std::uint8_t, 4>;

// 8 bit picture, rows start at the top left
struct Image {
    int width = 0;
    int height = 0;
    std::vector<Pixel> pixels;

    Image() = default;
    Image(int width, int height, const Pixel& fill);

    // opaque, the way a window shows it
    explicit Image(const PixelData& data);

    Pixel& at(int x, int y) { return pixels.at(static_cast<std::size_t>(y) * width + x); }
    const Pixel& at(int x, int y) const { return pixels.at(static_cast<std::size_t>(y) * width + x); }

    // true if every pixel has the same color, so nothing was drawn
    bool isFlat() const;

    // both throw on failure, save creates missing folders
    void save(const std::filesystem::path& path) const;
    static Image load(const std::filesystem::path& path);
};

struct ImageTolerance {
    // largest channel difference that still counts as equal, out of 255
    int channel = 8;

    // share of pixels that may be further off than that
    float pixels = 0.001f;
};

struct ImageComparison {
    bool matches = false;
    bool sameSize = false;
    int differentPixels = 0;
    int largestDifference = 0;

    // the actual image dimmed, with differing pixels in red, empty if the sizes differ
    Image difference;
};

ImageComparison compareImages(const Image& expected, const Image& actual, const ImageTolerance& tolerance = {});

// images side by side in a grid, left to right and then down
Image tileImages(const std::vector<Image>& images);

} // namespace kerf::test
