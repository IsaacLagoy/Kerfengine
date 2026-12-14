#include <kerf/input/Mouse.h>
#include <kerf/node/camera/AbstractCamera.h>


namespace kerf {

// ---------------------------------------------------
// Window access
// ---------------------------------------------------

MouseState Mouse::readState() const {
    if (!window)
    {
        return simulated;
    }

    double mx = 0.0;
    double my = 0.0;
    glfwGetCursorPos(window, &mx, &my);

    MouseState state;
    state.position = glm::vec2(static_cast<float>(mx), static_cast<float>(my));
    state.left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    state.right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    state.middle = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
    return state;
}

glm::ivec2 Mouse::getWindowSize() const {
    glm::ivec2 size = simulatedWindowSize;
    if (window)
    {
        glfwGetWindowSize(window, &size.x, &size.y);
    }
    return size;
}

glm::ivec2 Mouse::getFramebufferSize() const {
    glm::ivec2 size = simulatedWindowSize;
    if (window)
    {
        glfwGetFramebufferSize(window, &size.x, &size.y);
    }
    return size;
}

glm::vec2 Mouse::clampToWindow(const glm::vec2& point) const {
    return glm::clamp(point, glm::vec2(0.0f), glm::vec2(getWindowSize()));
}

void Mouse::simulate(const MouseState& state) {
    simulated = state;
}

void Mouse::setSimulatedWindowSize(const glm::ivec2& size) {
    simulatedWindowSize = size;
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
        position = clampToWindow(readState().position);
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
    if (window)
    {
        glfwSetInputMode(window, GLFW_CURSOR, glfwMode);
    }

    // put real on virtual location
    if (wasCaptured && !isCaptured)
    {
        virtualCursor = false;
        if (mode != CursorMode::Locked)
        {
            if (window)
            {
                glfwSetCursorPos(window, position.x, position.y);
            }
            simulated.position = position;
        }
    }

    // raw motion only matters while locked
    if (window && glfwRawMouseMotionSupported())
    {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, mode == CursorMode::Locked ? GLFW_TRUE : GLFW_FALSE);
    }

    appliedCursorMode = mode;
}

glm::vec2 Mouse::mouseWorld(const AbstractCamera& camera, const Viewport& viewport) {
    const double mx = static_cast<double>(position.x);
    const double my = static_cast<double>(position.y);

    const glm::ivec2 windowSize = getWindowSize();
    const glm::ivec2 framebufferSize = getFramebufferSize();

    if (windowSize.x <= 0 || windowSize.y <= 0) 
    {
        return glm::vec2(0.0f);
    }

    const glm::vec2 screen(
        static_cast<float>(mx * static_cast<double>(framebufferSize.x) / static_cast<double>(windowSize.x)),
        static_cast<float>(my * static_cast<double>(framebufferSize.y) / static_cast<double>(windowSize.y))
    );
    return camera.screenToWorld(viewport, screen);
}

void Mouse::update() {
    const MouseState state = readState();
    const glm::vec2 raw = state.position;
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
        position = clampToWindow(position);
    }
    lastRawPosition = raw;

    bool wasLeftPressed = leftMousePressed;
    bool wasRightPressed = rightMousePressed;
    bool wasMiddlePressed = middleMousePressed;

    leftMousePressed = state.left;
    rightMousePressed = state.right;
    middleMousePressed = state.middle;

    leftMouseDown = leftMousePressed && !wasLeftPressed;
    rightMouseDown = rightMousePressed && !wasRightPressed;
    middleMouseDown = middleMousePressed && !wasMiddlePressed;

    leftMouseUp = !leftMousePressed && wasLeftPressed;
    rightMouseUp = !rightMousePressed && wasRightPressed;
    middleMouseUp = !middleMousePressed && wasMiddlePressed;
}

} // namespace kerf