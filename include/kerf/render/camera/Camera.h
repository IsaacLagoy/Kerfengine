#pragma once

#include <glm/glm.hpp>

#include <map>
#include <string>


namespace kerf {

class Camera {
private:
    float aspect;
    float zoom;
    float near = -1000.0f;
    float far = 1000.0f;
    glm::vec2 position = glm::vec2(0.0f);

    float viewportWidth = 1.0f;
    float viewportHeight = 1.0f;

    // the view is 2 / zoom wide, or 2 / zoom tall when set
    bool keepHeight = false;

    // where the rendered image lands in the window, in framebuffer pixels (x, y, width, height), top-left origin
    glm::vec4 screenRect = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);

    glm::mat4 proj = glm::mat4(1.0f);
    glm::mat4 view = glm::mat4(1.0f);

public:
    Camera(int viewportWidth, int viewportHeight, float zoom);
    ~Camera();

    void resize(int viewportWidth, int viewportHeight, bool keepHeight = false);
    void setScreenRect(float x, float y, float width, float height);

    void setAspect(float aspect);
    void setZoom(float zoom);
    void setClipRange(float near, float far);
    void setPosition(const glm::vec2& position);

    glm::mat4 getProjection() const;
    glm::mat4 getView() const;
    glm::vec2 getPosition() const;
    float getNear() const;
    float getFar() const;

    glm::vec2 screenToWorld(const glm::vec2& screen) const;
    glm::vec2 worldToScreen(const glm::vec2& world) const;

    // Corners of the presented image in world space, keyed "topLeft", "topRight", "bottomLeft", "bottomRight".
    std::map<std::string, glm::vec2> getWindowCorners() const;

private:
    void updateProjection();
    void updateView();
};

} // namespace kerf