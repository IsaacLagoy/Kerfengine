#include <kerf/render/shared/Window.h>

#include <stdexcept>


namespace kerf {

namespace {

// GLFW has to know what will draw to a window before creating it
void hintGraphicsAPI()
{
#if defined(KERF_USE_OPENGL)
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);

    // increase depth buffer precision
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    // enable MSAA
    glfwWindowHint(GLFW_SAMPLES, 4);

    // request version 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required on macOS
#elif defined(KERF_USE_VULKAN)
    // Vulkan attaches itself to a plain window
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
#endif
}

} // namespace

Window::Window(int width, int height, bool resizable, bool headless) :
    headless(headless),
    headlessSize(width, height)
{
    // no dock icon or menu bar on macOS
    glfwInitHint(GLFW_COCOA_MENUBAR, headless ? GLFW_FALSE : GLFW_TRUE);

    if (!glfwInit())
    {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    hintGraphicsAPI();
    glfwWindowHint(GLFW_RESIZABLE, resizable ? GLFW_TRUE : GLFW_FALSE);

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

    glfwSetTime(0.0);
}

Window::~Window()
{
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Window::close() const
{
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void Window::resize(int width, int height)
{
    if (headless)
    {
        headlessSize = glm::ivec2(width, height);
        return;
    }

    glfwSetWindowSize(window, width, height);
}

bool Window::shouldClose() const
{
    return glfwWindowShouldClose(window);
}

void Window::getFramebufferSize(int& width, int& height) const
{
    if (headless)
    {
        width = headlessSize.x;
        height = headlessSize.y;
        return;
    }

    glfwGetFramebufferSize(window, &width, &height);
}

bool Window::isHeadless() const
{
    return headless;
}

GLFWwindow* Window::getWindow() const
{
    return window;
}

void Window::setTitle(const std::string& title) const
{
    glfwSetWindowTitle(window, title.c_str());
}

} // namespace kerf
