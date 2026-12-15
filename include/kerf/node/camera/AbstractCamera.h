#pragma once

#include <kerf/node/camera/Projection.h>
#include <kerf/shared/Structs.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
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
 * looks along the -z of its node
 * scale does not change what it sees, zooming is up to the projection
 */
class AbstractCamera {
private:
    // the same object as this camera
    Node3d& node;

    // never null
    std::unique_ptr<Projection> projection;

public:
    // --------------------------------------------
    // Rule of 5
    // --------------------------------------------

    virtual ~AbstractCamera();

    AbstractCamera(const AbstractCamera& other) = delete;
    AbstractCamera(AbstractCamera&& other) = delete;
    AbstractCamera& operator=(const AbstractCamera& other) = delete;
    AbstractCamera& operator=(AbstractCamera&& other) = delete;

    // ------------------------------------------------
    // Getters
    // ------------------------------------------------

    // matrices
    const Projection& getProjection() const;

    // world to camera
    glm::mat4 getView() const;

    // for moving a camera that is only known as abstract, like Scene::getCamera
    Node3d& getNode();
    const Node3d& getNode() const;

    // ------------------------------------------------
    // Setters
    // ------------------------------------------------

    // copies it and keeps the position, see Projection::getFramingZ when switching to perspective
    void setProjection(const Projection& projection);

    // ------------------------------------------------
    // conversions, screen positions are framebuffer pixels with a top-left origin
    // ------------------------------------------------

    // everything under the pixel, starting on the near plane
    Ray screenToRay(const Viewport& viewport, const glm::vec2& screen) const;

    // on the z = 0 plane, infinite if the camera looks along it or a perspective camera does not see it there
    glm::vec2 screenToWorld(const Viewport& viewport, const glm::vec2& screen) const;

    // the point under the pixel at a distance in front of the camera, measured straight ahead and not along the ray
    // infinite if a perspective camera is given a distance that is not in front of it
    glm::vec3 screenToWorld3d(const Viewport& viewport, const glm::vec2& screen, float distance) const;

    // points behind the camera work too, perspective flips them to the opposite side of the image center
    // infinite if the point is level with a perspective camera, neither in front nor behind
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec3& world) const;

    // on the z = 0 plane
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec2& world) const;

    // Corners of the presented image on the z = 0 plane, keyed "topLeft", "topRight", "bottomLeft", "bottomRight".
    std::map<std::string, glm::vec2> getWindowCorners(const Viewport& viewport) const;

    // Corners of the presented image at a distance in front of the camera, keyed like getWindowCorners and infinite like screenToWorld3d.
    std::map<std::string, glm::vec3> getWindowCorners3d(const Viewport& viewport, float distance) const;

protected:
    // copies the projection, inherit from the node first so it outlives the camera
    AbstractCamera(Node3d& node, const Projection& projection);

    // call from exitScene of the node
    void leaveScene(Scene* scene);

    // turns of all parents without their scale, return it from getParentAxes of the node
    glm::quat getParentRotation() const;

private:
    // w is the distance in front of a perspective camera and always 1 for orthographic
    glm::vec4 worldToClip(const Viewport& viewport, const glm::vec3& world) const;

    Ray ndcToRay(const Viewport& viewport, const glm::vec2& ndc) const;
    glm::vec2 ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const;
    glm::vec3 ndcToWorld3d(const Viewport& viewport, const glm::vec2& ndc, float distance) const;
};

} // namespace kerf
