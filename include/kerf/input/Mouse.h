#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>


namespace kerf {    
    
// forward declaration
class Camera;

enum class CursorMode { 
    Normal, 
    Hidden, 
    Captured, // also hides and manually moves to center bc mac L
    Locked // use for 3d
};

class Mouse {
private:
    GLFWwindow* window; // non-owning pointer to the window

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

    // sets the window cursor mode
    void applyCursor(CursorMode mode);
    CursorMode getAppliedCursor() const { return appliedCursorMode; }
    bool getVirtual() const { return virtualCursor; }

    // position
    glm::vec2 getPosition() const { return position; }
    glm::vec2 mouseWorld(Camera& camera);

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

};

} // namespace kerf