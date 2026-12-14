#pragma once

#include <glm/glm.hpp>

#include <map>
#include <string>


namespace kerf {

// forward declaration
class Viewport;

/**
 * @brief Where a scene is seen from and how much of it
 *
 * knows nothing about the window or the image it is drawn to
 * functions that need those take the viewport of the view they are for
 */
class Camera {
private:
    // the view is 2 / zoom along the side the viewport keeps
    float zoom;
    float near = -1000.0f;
    float far = 1000.0f;
    glm::vec2 position = glm::vec2(0.0f);

    glm::mat4 view = glm::mat4(1.0f);

public:
    explicit Camera(float zoom);
    ~Camera();

    void setZoom(float zoom);
    void setClipRange(float near, float far);
    void setPosition(const glm::vec2& position);

    // throws if the viewport was never told which side to keep
    glm::mat4 getProjection(const Viewport& viewport) const;
    glm::mat4 getView() const;
    glm::vec2 getPosition() const;
    float getNear() const;
    float getFar() const;

    // screen positions are framebuffer pixels, top-left origin
    glm::vec2 screenToWorld(const Viewport& viewport, const glm::vec2& screen) const;
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec2& world) const;

    // Corners of the presented image in world space, keyed "topLeft", "topRight", "bottomLeft", "bottomRight".
    std::map<std::string, glm::vec2> getWindowCorners(const Viewport& viewport) const;

private:
    glm::vec2 ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const;
    void updateView();
};

} // namespace kerf
