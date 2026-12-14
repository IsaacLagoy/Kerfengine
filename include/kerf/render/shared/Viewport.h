#pragma once

#include <glm/glm.hpp>


namespace kerf {

/**
 * @brief The size a scene is rendered at and where that image lands in the window
 *
 * holds no graphics API state, so every backend shares it
 * cameras take one when they need it and never store it
 */
class Viewport {
public:
    enum class KeepDim {
        Invalid,
        Width,
        Height
    };

private:
    // pixels of the target rendered to
    glm::ivec2 size = glm::ivec2(1);

    // the camera's zoom sets the visible width, or the visible height when set
    KeepDim keepDim = KeepDim::Width;

    // where the image lands in the window, in framebuffer pixels (x, y, width, height), top-left origin
    glm::vec4 screenRect = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);

public:
    Viewport() = default;

    /**
     * @brief Construct a viewport whose image covers the whole window
     *
     * @param size
     */
    explicit Viewport(const glm::ivec2& size);

    // ------------------------------------------------
    // Functions
    // ------------------------------------------------

    /**
     * @brief converts window pixels to normalized coordinates
     *
     * @param screen framebuffer pixels, top-left origin
     * @return glm::vec2 +-1 inside the image with y up, beyond that over the bars
     */
    glm::vec2 screenToNdc(const glm::vec2& screen) const;

    /**
     * @brief converts normalized coordinates to window pixels
     *
     * @param ndc +-1 inside the image with y up
     * @return glm::vec2 framebuffer pixels, top-left origin
     */
    glm::vec2 ndcToScreen(const glm::vec2& ndc) const;

    // ------------------------------------------------
    // Getters
    // ------------------------------------------------

    const glm::ivec2& getSize() const;

    // width / height of the rendered image
    float getAspect() const;

    bool getKeepHeight() const;
    const glm::vec4& getScreenRect() const;

    // ------------------------------------------------
    // Setters
    // ------------------------------------------------

    /**
     * @brief set by the scene pass from its output target
     *
     * @param size at least one pixel on each side
     * @param keepHeight true for TargetSize::Mode::FitHeight
     */
    void setSize(const glm::ivec2& size, bool keepHeight = false);

    /**
     * @brief set by present once the image is fit to the window
     *
     * @param screenRect framebuffer pixels (x, y, width, height), top-left origin
     */
    void setScreenRect(const glm::vec4& screenRect);
};

} // namespace kerf
