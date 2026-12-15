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

    // "plane" positions are 2d on the z = 0 plane, "world" positions are 3d anywhere

    // everything under the pixel, starting on the near plane
    Ray screenToRay(const Viewport& viewport, const glm::vec2& screen) const;

    // infinite if the camera looks along the plane or a perspective camera does not see it there
    glm::vec2 screenToPlane(const Viewport& viewport, const glm::vec2& screen) const;

    // the point under the pixel at a distance in front of the camera, measured straight ahead and not along the ray
    // infinite if a perspective camera is given a distance that is not in front of it
    glm::vec3 screenToWorld(const Viewport& viewport, const glm::vec2& screen, float distance) const;

    // same as worldToScreen at z = 0
    glm::vec2 planeToScreen(const Viewport& viewport, const glm::vec2& plane) const;

    // points behind the camera work too, perspective flips them to the opposite side of the image center
    // infinite if the point is level with a perspective camera, neither in front nor behind
    glm::vec2 worldToScreen(const Viewport& viewport, const glm::vec3& world) const;

    // corners of the presented image like screenToPlane, keyed "topLeft", "topRight", "bottomLeft", "bottomRight"
    std::map<std::string, glm::vec2> getPlaneCorners(const Viewport& viewport) const;

    // corners of the presented image like screenToWorld, keyed like getPlaneCorners
    std::map<std::string, glm::vec3> getWorldCorners(const Viewport& viewport, float distance) const;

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
    glm::vec2 ndcToPlane(const Viewport& viewport, const glm::vec2& ndc) const;
    glm::vec3 ndcToWorld(const Viewport& viewport, const glm::vec2& ndc, float distance) const;
};

} // namespace kerf
