#pragma once

#include <kerf/node/camera/Projection.h>
#include <kerf/shared/Structs.h>

#include <glm/glm.hpp>

#include <map>
#include <memory>
#include <string>


namespace kerf {

// forward declarations
class Node3d;
class Scene;
class Viewport;

/**
 * @brief Where a scene is seen from and how much of it
 *
 * shared by Camera2d and Camera3d, which add the node that places it
 * looks along the -z of its node and follows its parents
 * scale does not change what it sees, zooming is up to the projection
 * leaving the scene or being deleted also clears it as the scene's camera
 * knows nothing about the window or the image it is drawn to
 * functions that need those take the viewport of the view they are for
 */
class AbstractCamera {
private:
    // the same object as this camera
    Node3d& node;

    // never null
    std::unique_ptr<Projection> projection;

public:
    virtual ~AbstractCamera();

    AbstractCamera(const AbstractCamera& other) = delete;
    AbstractCamera(AbstractCamera&& other) = delete;
    AbstractCamera& operator=(const AbstractCamera& other) = delete;
    AbstractCamera& operator=(AbstractCamera&& other) = delete;

    // copies it and keeps the position, see Projection::getFramingZ when switching to perspective
    void setProjection(const Projection& projection);

    const Projection& getProjection() const;

    // for moving a camera that is only known as abstract, like Scene::getCamera
    Node3d& getNode();
    const Node3d& getNode() const;

    // world to camera, only uses the position and the turns of the node and its parents
    glm::mat4 getView() const;

    // ------------------------------------------------
    // conversions, screen positions are framebuffer pixels with a top-left origin
    // ------------------------------------------------

    // everything under the pixel, starting on the near plane
    Ray screenToRay(const Viewport& viewport, const glm::vec2& screen) const;

    // on the z = 0 plane, infinite if the camera looks along it or a perspective camera does not see it there
    glm::vec2 screenToWorld(const Viewport& viewport, const glm::vec2& screen) const;

    // infinite if the point is behind a perspective camera
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec3& world) const;

    // on the z = 0 plane
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec2& world) const;

    // Corners of the presented image on the z = 0 plane, keyed "topLeft", "topRight", "bottomLeft", "bottomRight".
    std::map<std::string, glm::vec2> getWindowCorners(const Viewport& viewport) const;

protected:
    // copies the projection, inherit from the node first so it outlives the camera
    AbstractCamera(Node3d& node, const Projection& projection);

    // call from exitScene of the node
    void leaveScene(Scene* scene);

private:
    // w is the distance in front of a perspective camera and always 1 for orthographic
    glm::vec4 worldToClip(const Viewport& viewport, const glm::vec3& world) const;

    Ray ndcToRay(const Viewport& viewport, const glm::vec2& ndc) const;
    glm::vec2 ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const;
};

} // namespace kerf
