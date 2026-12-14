#pragma once

#include <array>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>


namespace kerf {
    
class Keyboard {
private:
    GLFWwindow* window; // nullptr reads the simulated keys instead

    std::array<bool, GLFW_KEY_LAST + 1> keysSimulated{};
    std::array<bool, GLFW_KEY_LAST + 1> keysPressed{};
    std::array<bool, GLFW_KEY_LAST + 1> keysDown{};
    std::array<bool, GLFW_KEY_LAST + 1> keysUp{};

public:
    Keyboard(GLFWwindow* window);
    ~Keyboard();

    void update();

    // holds or releases a key, takes effect on the next update, only used without a window
    void simulate(int key, bool pressed);
    void clearSimulated();

    bool getPressed(int key) const { return keysPressed[key]; }
    bool getDown(int key) const { return keysDown[key]; }
    bool getUp(int key) const { return keysUp[key]; }
};

} // namespace kerf