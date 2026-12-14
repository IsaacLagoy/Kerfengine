#include "Image.h"

#include <stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>


namespace kerf::test {

Image::Image(int width, int height, const Pixel& fill) :
    width(width),
    height(height),
    pixels(static_cast<std::size_t>(width) * height, fill)
{}

Image::Image(const PixelData& data) :
    width(data.width),
    height(data.height)
{
    const auto toByte = [](float value) {
        return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
    };

    pixels.reserve(data.pixels.size());
    for (const glm::vec4& pixel : data.pixels)
    {
        pixels.push_back({ toByte(pixel.r), toByte(pixel.g), toByte(pixel.b), 255 });
    }
}

bool Image::isFlat() const
{
    return std::all_of(pixels.begin(), pixels.end(), [&](const Pixel& pixel) { return pixel == pixels.front(); });
}

void Image::save(const std::filesystem::path& path) const
{
    std::filesystem::create_directories(path.parent_path());
    if (!stbi_write_png(path.string().c_str(), width, height, 4, pixels.data(), width * 4))
    {
        throw std::runtime_error("could not write " + path.string());
    }
}

Image Image::load(const std::filesystem::path& path)
{
    // the engine flips the textures it loads
    stbi_set_flip_vertically_on_load(0);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* bytes = stbi_load(path.string().c_str(), &width, &height, &channels, 4);
    if (!bytes)
    {
        throw std::runtime_error("could not read " + path.string());
    }

    Image image(width, height, Pixel{});
    for (std::size_t i = 0; i < image.pixels.size(); ++i)
    {
        std::copy_n(bytes + i * 4, 4, image.pixels[i].begin());
    }
    stbi_image_free(bytes);
    return image;
}

ImageComparison compareImages(const Image& expected, const Image& actual, const ImageTolerance& tolerance)
{
    ImageComparison result;
    result.sameSize = expected.width == actual.width && expected.height == actual.height;
    if (!result.sameSize)
    {
        return result;
    }

    result.difference = actual;
    for (std::size_t i = 0; i < actual.pixels.size(); ++i)
    {
        int largest = 0;
        for (std::size_t c = 0; c < 4; ++c)
        {
            largest = std::max(largest, std::abs(int{ expected.pixels[i][c] } - int{ actual.pixels[i][c] }));
        }
        result.largestDifference = std::max(result.largestDifference, largest);

        Pixel& shown = result.difference.pixels[i];
        if (largest > tolerance.channel)
        {
            ++result.differentPixels;
            shown = { 255, 0, 0, 255 };
        }
        else
        {
            shown = {
                static_cast<std::uint8_t>(shown[0] / 4),
                static_cast<std::uint8_t>(shown[1] / 4),
                static_cast<std::uint8_t>(shown[2] / 4),
                255
            };
        }
    }

    const float allowed = tolerance.pixels * static_cast<float>(actual.pixels.size());
    result.matches = static_cast<float>(result.differentPixels) <= allowed;
    return result;
}

Image tileImages(const std::vector<Image>& images)
{
    if (images.empty())
    {
        return {};
    }

    constexpr int GAP = 4;
    const int count = static_cast<int>(images.size());
    const int columns = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count))));
    const int rows = (count + columns - 1) / columns;

    // every cell fits the largest image
    int cellWidth = 0;
    int cellHeight = 0;
    for (const Image& image : images)
    {
        cellWidth = std::max(cellWidth, image.width);
        cellHeight = std::max(cellHeight, image.height);
    }

    Image sheet(columns * (cellWidth + GAP) - GAP, rows * (cellHeight + GAP) - GAP, Pixel{ 255, 255, 255, 255 });
    for (int i = 0; i < count; ++i)
    {
        const Image& image = images[static_cast<std::size_t>(i)];
        const int left = (i % columns) * (cellWidth + GAP);
        const int top = (i / columns) * (cellHeight + GAP);
        for (int y = 0; y < image.height; ++y)
        {
            for (int x = 0; x < image.width; ++x)
            {
                sheet.at(left + x, top + y) = image.at(x, y);
            }
        }
    }
    return sheet;
}

} // namespace kerf::test
