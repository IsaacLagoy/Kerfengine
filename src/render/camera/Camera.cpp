#include <kerf/render/camera/Camera.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/shared/Const.h>
#include <glm/gtc/matrix_transform.hpp>

namespace kerf {

Camera::Camera(const Projection& projection) :
    projection(projection.clone()),
    position(0.0f, 0.0f, projection.getFramingZ(1.0f))
{
    updateView();
}

Camera::~Camera() {}

Camera::Camera(const Camera& other) :
    projection(other.projection->clone()),
    position(other.position),
    view(other.view)
{}

Camera& Camera::operator=(const Camera& other)
{
    projection = other.projection->clone();
    position = other.position;
    view = other.view;
    return *this;
}

void Camera::setProjection(const Projection& projection)
{
    this->projection = projection.clone();
}

void Camera::setPosition(const glm::vec3& position)
{
    this->position = position;
    updateView();
}

void Camera::setZ(float z)
{
    setPosition(glm::vec3(position.x, position.y, z));
}

void Camera::setPosition(const glm::vec2& position)
{
    setPosition(glm::vec3(position, this->position.z));
}

const Projection& Camera::getProjection() const
{
    return *projection;
}

glm::mat4 Camera::getView() const
{
    return view;
}

glm::vec3 Camera::getPosition() const
{
    return position;
}

// ------------------------------------------------
// conversions
// ------------------------------------------------

Ray Camera::screenToRay(const Viewport& viewport, const glm::vec2& screen) const
{
    return ndcToRay(viewport, viewport.screenToNdc(screen));
}

glm::vec2 Camera::screenToWorld(const Viewport& viewport, const glm::vec2& screen) const
{
    return ndcToWorld(viewport, viewport.screenToNdc(screen));
}

glm::vec2 Camera::worldToScreen(const Viewport& viewport, const glm::vec3& world) const
{
    const glm::vec4 clip = worldToClip(viewport, world);
    if (clip.w <= 0.0f)
    {
        return glm::vec2(INFINITY_FLOAT);
    }
    return viewport.ndcToScreen(glm::vec2(clip) / clip.w);
}

glm::vec2 Camera::worldToScreen(const Viewport& viewport, const glm::vec2& world) const
{
    return worldToScreen(viewport, glm::vec3(world, 0.0f));
}

std::map<std::string, glm::vec2> Camera::getWindowCorners(const Viewport& viewport) const
{
    return {
        { "topLeft", ndcToWorld(viewport, glm::vec2(-1.0f, 1.0f)) },
        { "topRight", ndcToWorld(viewport, glm::vec2(1.0f, 1.0f)) },
        { "bottomLeft", ndcToWorld(viewport, glm::vec2(-1.0f, -1.0f)) },
        { "bottomRight", ndcToWorld(viewport, glm::vec2(1.0f, -1.0f)) },
    };
}

glm::vec4 Camera::worldToClip(const Viewport& viewport, const glm::vec3& world) const
{
    return projection->getMatrix(viewport) * view * glm::vec4(world, 1.0f);
}

Ray Camera::ndcToRay(const Viewport& viewport, const glm::vec2& ndc) const
{
    // unproject at two depths, the far plane is avoided because it loses precision when it is far away
    const glm::mat4 inverseProjection = glm::inverse(projection->getMatrix(viewport));
    glm::vec4 start = inverseProjection * glm::vec4(ndc, -1.0f, 1.0f);
    glm::vec4 end = inverseProjection * glm::vec4(ndc, 0.0f, 1.0f);
    start /= start.w;
    end /= end.w;

    const glm::mat4 inverseView = glm::inverse(view);
    return {
        .origin = glm::vec3(inverseView * start),
        .direction = glm::normalize(glm::vec3(inverseView * (end - start)))
    };
}

glm::vec2 Camera::ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const
{
    const Ray ray = ndcToRay(viewport, ndc);
    const glm::vec2 world(ray.origin - ray.direction * (ray.origin.z / ray.direction.z));

    // the line also meets planes behind the camera
    if (worldToClip(viewport, glm::vec3(world, 0.0f)).w <= 0.0f)
    {
        return glm::vec2(INFINITY_FLOAT);
    }
    return world;
}

void Camera::updateView()
{
    view = glm::translate(glm::mat4(1.0f), -position);
}

} // namespace kerf
