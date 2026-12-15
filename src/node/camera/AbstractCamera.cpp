#include <kerf/node/camera/AbstractCamera.h>
#include <kerf/node/Node3d.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/scene/Scene.h>
#include <kerf/shared/Const.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace kerf {

AbstractCamera::AbstractCamera(Node3d& node, const Projection& projection) :
    node(node),
    projection(projection.clone())
{}

AbstractCamera::~AbstractCamera()
{
    // deleting a node does not call exitScene
    if (Scene* scene = node.getScene())
    {
        leaveScene(scene);
    }
}

void AbstractCamera::setProjection(const Projection& projection)
{
    this->projection = projection.clone();
}

const Projection& AbstractCamera::getProjection() const
{
    return *projection;
}

Node3d& AbstractCamera::getNode()
{
    return node;
}

const Node3d& AbstractCamera::getNode() const
{
    return node;
}

glm::mat4 AbstractCamera::getView() const
{
    const glm::quat rotation = getParentRotation() * node.getRotation();
    const glm::mat4 inverseRotation = glm::mat4_cast(glm::conjugate(glm::normalize(rotation)));
    return glm::translate(inverseRotation, -node.getWorldPosition());
}

glm::quat AbstractCamera::getParentRotation() const
{
    // adds up the turns instead of using getWorldRotation, which turns upside down under a parent mirrored in x
    glm::quat rotation(1.0f, 0.0f, 0.0f, 0.0f);
    for (const Node3d* parent = node.getParent(); parent; parent = parent->getParent())
    {
        rotation = parent->getRotation() * rotation;
    }

    return glm::normalize(rotation);
}

void AbstractCamera::leaveScene(Scene* scene)
{
    if (scene->getCamera() == this)
    {
        scene->setCamera(nullptr);
    }
}

// ------------------------------------------------
// conversions
// ------------------------------------------------

Ray AbstractCamera::screenToRay(const Viewport& viewport, const glm::vec2& screen) const
{
    return ndcToRay(viewport, viewport.screenToNdc(screen));
}

glm::vec2 AbstractCamera::screenToWorld(const Viewport& viewport, const glm::vec2& screen) const
{
    return ndcToWorld(viewport, viewport.screenToNdc(screen));
}

glm::vec3 AbstractCamera::screenToWorld3d(const Viewport& viewport, const glm::vec2& screen, float distance) const
{
    return ndcToWorld3d(viewport, viewport.screenToNdc(screen), distance);
}

glm::vec2 AbstractCamera::worldToScreen(const Viewport& viewport, const glm::vec3& world) const
{
    const glm::vec4 clip = worldToClip(viewport, world);
    if (clip.w == 0.0f)
    {
        return glm::vec2(INFINITY_FLOAT);
    }
    return viewport.ndcToScreen(glm::vec2(clip) / clip.w);
}

glm::vec2 AbstractCamera::worldToScreen(const Viewport& viewport, const glm::vec2& world) const
{
    return worldToScreen(viewport, glm::vec3(world, 0.0f));
}

std::map<std::string, glm::vec2> AbstractCamera::getWindowCorners(const Viewport& viewport) const
{
    return {
        { "topLeft", ndcToWorld(viewport, glm::vec2(-1.0f, 1.0f)) },
        { "topRight", ndcToWorld(viewport, glm::vec2(1.0f, 1.0f)) },
        { "bottomLeft", ndcToWorld(viewport, glm::vec2(-1.0f, -1.0f)) },
        { "bottomRight", ndcToWorld(viewport, glm::vec2(1.0f, -1.0f)) },
    };
}

std::map<std::string, glm::vec3> AbstractCamera::getWindowCorners3d(const Viewport& viewport, float distance) const
{
    return {
        { "topLeft", ndcToWorld3d(viewport, glm::vec2(-1.0f, 1.0f), distance) },
        { "topRight", ndcToWorld3d(viewport, glm::vec2(1.0f, 1.0f), distance) },
        { "bottomLeft", ndcToWorld3d(viewport, glm::vec2(-1.0f, -1.0f), distance) },
        { "bottomRight", ndcToWorld3d(viewport, glm::vec2(1.0f, -1.0f), distance) },
    };
}

glm::vec4 AbstractCamera::worldToClip(const Viewport& viewport, const glm::vec3& world) const
{
    return projection->getMatrix(viewport) * getView() * glm::vec4(world, 1.0f);
}

Ray AbstractCamera::ndcToRay(const Viewport& viewport, const glm::vec2& ndc) const
{
    // unproject at two depths, the far plane is avoided because it loses precision when it is far away
    const glm::mat4 inverseProjection = glm::inverse(projection->getMatrix(viewport));
    glm::vec4 start = inverseProjection * glm::vec4(ndc, -1.0f, 1.0f);
    glm::vec4 end = inverseProjection * glm::vec4(ndc, 0.0f, 1.0f);
    start /= start.w;
    end /= end.w;

    const glm::mat4 inverseView = glm::inverse(getView());
    return {
        .origin = glm::vec3(inverseView * start),
        .direction = glm::normalize(glm::vec3(inverseView * (end - start)))
    };
}

glm::vec2 AbstractCamera::ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const
{
    const Ray ray = ndcToRay(viewport, ndc);
    // a ray parallel to the z = 0 plane never meets it
    if (glm::abs(ray.direction.z) < glm::epsilon<float>())
    {
        return glm::vec2(INFINITY_FLOAT);
    }

    const glm::vec2 world(ray.origin - ray.direction * (ray.origin.z / ray.direction.z));

    // the line also meets planes behind the camera
    if (worldToClip(viewport, glm::vec3(world, 0.0f)).w <= 0.0f)
    {
        return glm::vec2(INFINITY_FLOAT);
    }
    return world;
}

glm::vec3 AbstractCamera::ndcToWorld3d(const Viewport& viewport, const glm::vec2& ndc, float distance) const
{
    // everything at this distance shares the same clip z and w
    const glm::mat4 matrix = projection->getMatrix(viewport);
    const glm::vec4 ahead = matrix * glm::vec4(0.0f, 0.0f, -distance, 1.0f);
    if (ahead.w <= 0.0f)
    {
        return glm::vec3(INFINITY_FLOAT);
    }

    // only x and y are unprojected, z is already known and would lose precision far away
    const glm::vec2 side(glm::inverse(matrix) * glm::vec4(ndc * ahead.w, ahead.z, ahead.w));
    return glm::vec3(glm::inverse(getView()) * glm::vec4(side, -distance, 1.0f));
}

} // namespace kerf
