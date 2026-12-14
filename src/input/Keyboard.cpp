#include <kerf/input/Keyboard.h>


namespace kerf {

Keyboard::Keyboard(GLFWwindow* window) : window(window) {}

Keyboard::~Keyboard() {}

void Keyboard::update() {
    for (int i = 0; i < GLFW_KEY_LAST + 1; i++) 
    {
        bool wasPressed = keysPressed[i];

        keysPressed[i] = window ? glfwGetKey(window, i) == GLFW_PRESS : keysSimulated[i];
        keysDown[i] = keysPressed[i] && !wasPressed;
        keysUp[i] = !keysPressed[i] && wasPressed;
    }
}

void Keyboard::simulate(int key, bool pressed) {
    keysSimulated.at(key) = pressed;
}

void Keyboard::clearSimulated() {
    keysSimulated.fill(false);
}

} // namespace kerf