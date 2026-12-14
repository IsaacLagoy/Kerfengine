#include <kerf/render/camera/Camera.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/shared/Const.h>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

namespace kerf {
    
Camera::Camera(float zoom) : 
      zoom(zoom)
{
    updateView();
}

Camera::~Camera() {}

void Camera::setZoom(float zoom)
{
    this->zoom = zoom;
}

void Camera::setClipRange(float near, float far)
{
    this->near = near;
    this->far = far;
}

void Camera::setPosition(const glm::vec2& position)
{
    this->position = position;
    updateView();
}

glm::mat4 Camera::getProjection(const Viewport& viewport) const
{
    // zoom sets the kept side, the aspect the other one
    float halfW = 1.0f / zoom;
    float halfH = 1.0f / zoom;
    switch (viewport.getKeepDim())
    {
        case Viewport::KeepDim::Width: halfH = halfW / viewport.getAspect(); break;
        case Viewport::KeepDim::Height: halfW = halfH * viewport.getAspect(); break;
        case Viewport::KeepDim::Invalid:
            throw std::runtime_error(ANSI_RED + "[Camera] the viewport has no KeepDim, set it with setSize" + ANSI_RESET);
    }
    return glm::ortho(-halfW, halfW, -halfH, halfH, near, far);
}

glm::mat4 Camera::getView() const
{
    return view;
}

glm::vec2 Camera::getPosition() const
{
    return position;
}

float Camera::getNear() const
{
    return near;
}

float Camera::getFar() const
{
    return far;
}

glm::vec2 Camera::screenToWorld(const Viewport& viewport, const glm::vec2& screen) const
{
    return ndcToWorld(viewport, viewport.screenToNdc(screen));
}

glm::vec2 Camera::worldToScreen(const Viewport& viewport, const glm::vec2& world) const
{
    const glm::vec4 clip = getProjection(viewport) * view * glm::vec4(world, 0.0f, 1.0f);
    return viewport.ndcToScreen(glm::vec2(clip) / clip.w);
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

glm::vec2 Camera::ndcToWorld(const Viewport& viewport, const glm::vec2& ndc) const
{
    return glm::vec2(glm::inverse(getProjection(viewport) * view) * glm::vec4(ndc, 0.0f, 1.0f));
}

void Camera::updateView()
{
    view = glm::translate(glm::mat4(1.0f), glm::vec3(-position, 0.0f));
}

} // namespace kerf
