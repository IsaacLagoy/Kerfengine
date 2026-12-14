#include <kerf/render/context/Context.h>

#include <stdexcept>
#include <iostream>

namespace kerf {
    
Context::Context(int width, int height, bool resizable, bool headless) :
    headless(headless),
    headlessSize(width, height)
{
    initWindow(width, height, resizable);
    initGL();
}

Context::~Context()
{
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

void Context::swapBuffers() const
{
    glfwSwapBuffers(window);
}

bool Context::shouldClose() const
{
    return glfwWindowShouldClose(window);
}

void Context::close() const
{
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void Context::resize(int width, int height)
{
    if (headless)
    {
        headlessSize = glm::ivec2(width, height);
        return;
    }

    glfwSetWindowSize(window, width, height);
    glViewport(0, 0, width, height);
}

void Context::getFramebufferSize(int& width, int& height) const
{
    // a hidden window still reports the display's scaling
    if (headless)
    {
        width = headlessSize.x;
        height = headlessSize.y;
        return;
    }

    glfwGetFramebufferSize(window, &width, &height);
}

bool Context::isHeadless() const
{
    return headless;
}

GLFWwindow* Context::getWindow() const 
{
    return window;
}

void Context::setTitle(const std::string& title) const
{
    glfwSetWindowTitle(window, title.c_str());
}

void Context::initWindow(int width, int height, bool resizable)
{
    // no dock icon or menu bar on macOS
    glfwInitHint(GLFW_COCOA_MENUBAR, headless ? GLFW_FALSE : GLFW_TRUE);

    if (!glfwInit()) 
    {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    // increase depth buffer precision
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    // enable MSAA
    glfwWindowHint(GLFW_SAMPLES, 4);

    // set window resizable
    glfwWindowHint(GLFW_RESIZABLE, resizable);

    // request version 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // required on macOS

    // never show or focus a headless window
    glfwWindowHint(GLFW_VISIBLE, headless ? GLFW_FALSE : GLFW_TRUE);
    glfwWindowHint(GLFW_FOCUSED, headless ? GLFW_FALSE : GLFW_TRUE);

    // attempt to create the window
    window = glfwCreateWindow(width, height, "Kerfengine", nullptr, nullptr);
    if (!window)
    { 
        glfwTerminate();
        throw std::runtime_error("Failed to open window");
    }

    // set window user pointer and framebuffer size callback
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // set window to current context
    glfwMakeContextCurrent(window);
    glfwSetTime(0.0);
}

void Context::initGL() const
{
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        throw std::runtime_error("Failed to load GLAD");
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
}

void Context::framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* ctx = static_cast<Context*>(glfwGetWindowUserPointer(window));
    if (!ctx) return;
    if (!ctx->resizeCallbackFunction) return;
    ctx->resizeCallbackFunction(width, height);
}

void Context::setClearColor(const glm::vec4& color) const
{
    glClearColor(color.r, color.g, color.b, color.a);
}

} // namespace kerf