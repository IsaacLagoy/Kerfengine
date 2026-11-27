#include <kerf/engine/input/Mouse.h>
#include <kerf/engine/render/camera/Camera.h>


namespace kerf {

// ---------------------------------------------------
// Helpers
// ---------------------------------------------------

static glm::vec2 clampToWindow(GLFWwindow* window, const glm::vec2& point) {
    int winW = 0;
    int winH = 0;
    glfwGetWindowSize(window, &winW, &winH);
    return glm::clamp(point, glm::vec2(0.0f), glm::vec2(static_cast<float>(winW), static_cast<float>(winH)));
}

static glm::vec2 rawCursorPosition(GLFWwindow* window) {
    double mx = 0.0;
    double my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    return glm::vec2(static_cast<float>(mx), static_cast<float>(my));
}

// ---------------------------------------------------
// Mouse
// ---------------------------------------------------

Mouse::Mouse(GLFWwindow* window) : window(window) {}

Mouse::~Mouse() {}

void Mouse::applyCursor(CursorMode mode) {
    if (mode == appliedCursorMode) return;

    const bool wasCaptured = appliedCursorMode == CursorMode::Captured;
    const bool isCaptured = mode == CursorMode::Captured;

    // put virtual on real location
    if (isCaptured && !wasCaptured)
    {
        position = clampToWindow(window, rawCursorPosition(window));
        resetBaseline = true;
        virtualCursor = true;
    }

    int glfwMode = GLFW_CURSOR_NORMAL;
    switch (mode)
    {
        case CursorMode::Normal:
            glfwMode = GLFW_CURSOR_NORMAL;
            break;
        case CursorMode::Hidden:
            glfwMode = GLFW_CURSOR_HIDDEN;
            break;
        case CursorMode::Captured:
        case CursorMode::Locked:
            glfwMode = GLFW_CURSOR_DISABLED;
            break;
    }
    glfwSetInputMode(window, GLFW_CURSOR, glfwMode);

    // put real on virtual location
    if (wasCaptured && !isCaptured)
    {
        virtualCursor = false;
        if (mode != CursorMode::Locked)
        {
            glfwSetCursorPos(window, position.x, position.y);
        }
    }

    // raw motion only matters while locked
    if (glfwRawMouseMotionSupported())
    {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, mode == CursorMode::Locked ? GLFW_TRUE : GLFW_FALSE);
    }

    appliedCursorMode = mode;
}

glm::vec2 Mouse::mouseWorld(Camera& camera) {
    const double mx = static_cast<double>(position.x);
    const double my = static_cast<double>(position.y);

    int winW = 0;
    int winH = 0;
    int fbW = 0;
    int fbH = 0;
    glfwGetWindowSize(window, &winW, &winH);
    glfwGetFramebufferSize(window, &fbW, &fbH);

    if (winW <= 0 || winH <= 0) 
    {
        return glm::vec2(0.0f);
    }

    const glm::vec2 screen(
        static_cast<float>(mx * static_cast<double>(fbW) / static_cast<double>(winW)),
        static_cast<float>(my * static_cast<double>(fbH) / static_cast<double>(winH))
    );
    return camera.screenToWorld(screen);
}

void Mouse::update() {
    const glm::vec2 raw = rawCursorPosition(window);
    if (!virtualCursor)
    {
        position = raw;
    }
    else
    {
        // switching modes can jump the raw position
        if (!resetBaseline) 
        {
            position += raw - lastRawPosition;
        }
        resetBaseline = false;
        position = clampToWindow(window, position);
    }
    lastRawPosition = raw;

    bool wasLeftPressed = leftMousePressed;
    bool wasRightPressed = rightMousePressed;
    bool wasMiddlePressed = middleMousePressed;

    leftMousePressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    rightMousePressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    middleMousePressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;

    leftMouseDown = leftMousePressed && !wasLeftPressed;
    rightMouseDown = rightMousePressed && !wasRightPressed;
    middleMouseDown = middleMousePressed && !wasMiddlePressed;

    leftMouseUp = !leftMousePressed && wasLeftPressed;
    rightMouseUp = !rightMousePressed && wasRightPressed;
    middleMouseUp = !middleMousePressed && wasMiddlePressed;
}

} // namespace kerf