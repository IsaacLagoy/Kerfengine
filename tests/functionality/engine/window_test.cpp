#include "Harness.h"

#include <kerf/render/shared/Window.h>

using namespace kerf;

namespace {

glm::ivec2 framebufferSize(const Window& window)
{
    glm::ivec2 size(0);
    window.getFramebufferSize(size.x, size.y);
    return size;
}

} // namespace

TEST_CASE("a headless window keeps the requested size")
{
    Window window(320, 200, true, true);
    CHECK(window.isHeadless());
    CHECK(framebufferSize(window) == glm::ivec2(320, 200));

    window.resize(100, 50);
    CHECK(framebufferSize(window) == glm::ivec2(100, 50));
}

TEST_CASE("close asks the window to close")
{
    const Window window(320, 200, true, true);
    CHECK(!window.shouldClose());
    window.close();
    CHECK(window.shouldClose());
}

TEST_CASE("the window is made for the graphics API the engine is built with")
{
#if defined(KERF_USE_OPENGL)
    constexpr int API = GLFW_OPENGL_API;
#elif defined(KERF_USE_VULKAN)
    constexpr int API = GLFW_NO_API;
#endif

    const Window window(320, 200, true, true);
    CHECK(glfwGetWindowAttrib(window.getWindow(), GLFW_CLIENT_API) == API);
}
