#pragma once

#include <glm/glm.hpp>
#include <vector>


namespace kerf {

/**
 * @brief Pixels read back from the GPU, row by row from the top left
 *
 * unused channels are 0 and alpha is 1, depth is in the red channel
 */
struct PixelData {
    int width = 0;
    int height = 0;
    std::vector<glm::vec4> pixels;

    const glm::vec4& at(int x, int y) const { return pixels.at(static_cast<std::size_t>(y) * width + x); }
};

} // namespace kerf
