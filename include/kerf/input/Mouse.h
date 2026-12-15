#pragma once

#include <kerf/shared/Structs.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>


namespace kerf {    
    
// forward declarations
class AbstractCamera;
class Viewport;

class Mouse {
public:
    enum class CursorMode { 
        Invalid,
        Normal, 
        Hidden, 
        Captured, // also hides and manually moves to center bc mac L
        Locked // use for 3d
    };

    // position in window coordinates and held buttons, before any edge detection
    struct State {
        glm::vec2 position = glm::vec2(0.0f);
        bool left = false;
        bool right = false;
        bool middle = false;
    };

private:
    GLFWwindow* window; // non-owning pointer to the window, nullptr reads the simulated state instead

    State simulated;
    glm::ivec2 simulatedWindowSize = glm::ivec2(0);

    bool leftMouseUp = false;
    bool leftMouseDown = false;
    bool leftMousePressed = false;
    
    bool rightMouseUp = false;
    bool rightMouseDown = false;
    bool rightMousePressed = false;
    
    bool middleMouseUp = false;
    bool middleMouseDown = false;
    bool middleMousePressed = false;

    // cursor position in window coordinates
    glm::vec2 position = glm::vec2(0.0f);
    glm::vec2 lastRawPosition = glm::vec2(0.0f);

    // virtual cursor
    bool virtualCursor = false;
    bool resetBaseline = false;

    // mode currently set on the window
    CursorMode appliedCursorMode = CursorMode::Normal;

public:
    Mouse(GLFWwindow* window);
    ~Mouse();

    // update
    void update();

    // takes effect on the next update, only used without a window
    void simulate(const State& state);
    void setSimulatedWindowSize(const glm::ivec2& size);

    // sets the window cursor mode
    void applyCursor(CursorMode mode);
    CursorMode getAppliedCursor() const { return appliedCursorMode; }
    bool getVirtual() const { return virtualCursor; }

    // position
    glm::vec2 getPosition() const { return position; }

    // in framebuffer pixels, which the conversions of the camera take
    glm::vec2 getScreenPosition() const;

    // see AbstractCamera::screenToWorld, also infinite while the window has no size
    glm::vec2 mouseWorld(
        const AbstractCamera& camera, 
        const Viewport& viewport
    ) const;

    // see AbstractCamera::screenToWorld3d, also infinite while the window has no size
    glm::vec3 mouseWorld(
        const AbstractCamera& camera, 
        const Viewport& viewport, 
        float distance
    ) const;

    // see AbstractCamera::screenToRay, infinite and without a direction while the window has no size, so it hits nothing
    Ray mouseRay(
        const AbstractCamera& camera, 
        const Viewport& viewport
    ) const;

    // button
    bool getLeftDown() const { return leftMouseDown; }
    bool getLeftPressed() const { return leftMousePressed; }
    bool getLeftUp() const { return leftMouseUp; }

    bool getRightDown() const { return rightMouseDown; }
    bool getRightPressed() const { return rightMousePressed; }
    bool getRightUp() const { return rightMouseUp; }

    bool getMiddleDown() const { return middleMouseDown; }
    bool getMiddlePressed() const { return middleMousePressed; }
    bool getMiddleUp() const { return middleMouseUp; }

private:
    State readState() const;
    glm::ivec2 getWindowSize() const;
    glm::ivec2 getFramebufferSize() const;
    glm::vec2 clampToWindow(const glm::vec2& point) const;
};

} // namespace kerf