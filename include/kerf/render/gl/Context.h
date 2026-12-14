#pragma once

#include <kerf/render/interface/AbstractContext.h>
#include <string>


namespace kerf {

class Window;

/**
 * @brief The OpenGL context of a window
 * 
 */
class Context : public AbstractContext {
private:
    Window& window;

public:
    /**
     * @brief Makes the window's OpenGL context current and loads OpenGL
     * 
     * @param window must outlive the context
     */
    explicit Context(Window& window);

    /**
     * @brief Destroy the Context object
     * 
     */
    ~Context() override = default;

    Context(Context& other) = delete;
    Context& operator=(Context& context) = delete;
    Context(const Context&& other) = delete;
    Context& operator=(const Context&& context) = delete;

    // ------------------------------------------------
    // Functions
    // ------------------------------------------------

    /**
     * @brief Binds the window's framebuffer and sets the viewport to cover it
     * 
     */
    void bindBackBuffer() override;

    /**
     * @brief Swaps the GLFW window buffers displaying the back buffer to the screen
     * 
     */
    void swapBuffers() override;

    void finish() override;

    void checkErrors(const std::string& where) override;
};

} // namespace kerf
