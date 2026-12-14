#pragma once

#include <kerf/render/camera/Projection.h>
#include <kerf/shared/Structs.h>

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>


namespace kerf {

// forward declaration
class Viewport;

/**
 * @brief Where a scene is seen from and how much of it
 *
 * looks along -z
 * knows nothing about the window or the image it is drawn to
 * functions that need those take the viewport of the view they are for
 */
class Camera {
private:
    // never null
    std::unique_ptr<Projection> projection;
    glm::vec3 position;

    glm::mat4 view = glm::mat4(1.0f);

public:
    // copies the projection and starts where it frames layer 0 like zoom 1
    explicit Camera(const Projection& projection);
    ~Camera();

    // moving copies too, so every camera keeps a projection
    Camera(const Camera& other);
    Camera& operator=(const Camera& other);

    // copies it and keeps the position, see Projection::getFramingZ when switching to perspective
    void setProjection(const Projection& projection);

    void setPosition(const glm::vec3& position);
    void setZ(float z);

    // keeps z
    void setPosition(const glm::vec2& position);

    const Projection& getProjection() const;
    glm::mat4 getView() const;
    glm::vec3 getPosition() const;

    // ------------------------------------------------
    // conversions, screen positions are framebuffer pixels with a top-left origin
    // ------------------------------------------------

    // everything under the pixel, starting on the near plane
    Ray screenToRay(const Viewport& viewport, const glm::vec2& screen) const;

    // on the z = 0 plane, infinite if a perspective camera is not in front of it
    glm::vec2 screenToWorld(const Viewport& viewport, const glm::vec2& screen) const;

    // infinite if the point is behind a perspective camera
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec3& world) const;

    // on the z = 0 plane
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec2& world) const;

    // Corners of the presented image on the z = 0 plane, keyed "topLeft", "topRight", "bottomLeft", "bottomRight".
    std::map<std::string, glm::vec2> getWindowCorners(const Viewport& viewport) const;

private:
    // w is the distance in front of a perspective camera and always 1 for orthographic
    glm::vec4 worldToClip(const Viewport& viewport, const glm::vec3& world) const;

    Ray ndcToRay(const Viewport& viewport, const glm::vec2& ndc) const;
    glm::vec2 ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const;
    void updateView();
};

} // namespace kerf
