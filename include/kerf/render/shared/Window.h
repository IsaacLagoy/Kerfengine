#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>


namespace kerf {

/**
 * @brief The window on the desktop, its input and its size
 *
 * a context is made from it and draws to it
 */
class Window {
private:
    GLFWwindow* window = nullptr;

    // a hidden window still reports the display's scaling, so headless windows keep their own size
    bool headless;
    glm::ivec2 headlessSize;

public:
    /**
     * @brief Construct a new Window object
     *
     * @param width
     * @param height
     * @param resizable
     * @param headless keeps the window hidden, for tests and captures
     */
    Window(int width, int height, bool resizable = true, bool headless = false);

    /**
     * @brief Destroy the Window object, its context must be gone by then
     *
     */
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    // ------------------------------------------------
    // Functions
    // ------------------------------------------------

    /**
     * @brief asks the window to close, shouldClose is true from then on
     *
     */
    void close() const;

    /**
     * @brief resizes the window to the given size
     *
     * @param width
     * @param height
     */
    void resize(int width, int height);

    // ------------------------------------------------
    // Getters
    // ------------------------------------------------

    // true once the user pressed the x button or close was called
    bool shouldClose() const;

    /**
     * @brief get the size rendered to in pixels
     *
     * @param width
     * @param height
     */
    void getFramebufferSize(int& width, int& height) const;

    bool isHeadless() const;

    // for input and for contexts
    GLFWwindow* getWindow() const;

    // ------------------------------------------------
    // Setters
    // ------------------------------------------------

    void setTitle(const std::string& title) const;
};

} // namespace kerf
