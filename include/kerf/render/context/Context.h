#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>
#include <functional>

namespace kerf {

/**
 * @brief Handles internal context for standalone applications
 * 
 */
class Context {
private:
    GLFWwindow* window;

    // headless contexts keep their own size, the hidden window is never presented to
    bool headless = false;
    glm::ivec2 headlessSize = glm::ivec2(0);

    std::function<void(int, int)> resizeCallbackFunction;

public:
    /**
     * @brief Construct a new Context object
     * 
     * @param width 
     * @param height 
     * @param resizable 
     * @param headless keeps the window hidden, for tests and captures
     */
    Context(int width, int height, bool resizable=true, bool headless=false);

    /**
     * @brief Destroy the Context object
     * 
     */
    ~Context();

    /**
     * @brief Swaps the GLFW window buffers displaying the back buffer to the screen
     * 
     */
    void swapBuffers() const;

    /**
     * @brief Get whether GLFW think the window should close. Primarily used for closing the window vis its x button. 
     * 
     * @return true 
     * @return false 
     */
    bool shouldClose() const;

    void close() const;

    /**
     * @brief resizes the window to the given size.
     * 
     * @param width 
     * @param height 
     */
    void resize(int width, int height);

    /**
     * @brief Get the size rendered to in pixels
     * 
     * @param width 
     * @param height 
     */
    void getFramebufferSize(int& width, int& height) const;

    bool isHeadless() const;

    /**
     * @brief Get the Window object
     * 
     * @return GLFWwindow* 
     */
    GLFWwindow* getWindow() const;

    /**
     * @brief Set the Title object
     * 
     * @param title 
     */
    void setTitle(const std::string& title) const;

    /**
     * @brief Set the callback function for framebuffer size changes. Used to resize the window.
     * 
     * @param callback 
     */
    void setResizeCallback(std::function<void(int, int)> callback);

    void setClearColor(const glm::vec4& color) const;

private:
    /**
     * @brief Creates the context window with GLFW
     * 
     * @param width 
     * @param height 
     * @param resizable 
     */
    void initWindow(int width, int height, bool resizable);

    /**
     * @brief Sets the window as the current OpenGL context
     * 
     */
    void initGL() const;

    /**
     * @brief Callback function for framebuffer size changes. Used to resize the window.
     * 
     * @param window 
     * @param width 
     * @param height 
     */
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

};

} // namespace kerf