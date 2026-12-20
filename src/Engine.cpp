#include <kerf/Engine.h>

#include "render/pipeline/RenderPasses.h"

#include <kerf/render/interface/AbstractContext.h>
#include <kerf/scene/Scene.h>
#include <kerf/render/mesh/MeshServer.h>
#include <kerf/render/shader/ShaderServer.h>
#include <kerf/audio/SoundServer.h>
#include <kerf/render/texture/TextureServer.h>
#include <kerf/shared/Const.h>
#include "EmbeddedShaders.h"
#include "EmbeddedMeshes.h"
#include "EmbeddedImages.h"

// the graphics API is picked in CMake
#if defined(KERF_USE_OPENGL)
#include <kerf/render/gl/Context.h>
#elif defined(KERF_USE_VULKAN)
#error "Kerfengine has no Vulkan context yet, build with KERF_USE_OPENGL"
#endif

#include <span>
#include <stdexcept>
#include <string>


namespace kerf {

namespace {

// runs a pass, when headless it tells errors from the pass apart from older ones
template <typename Pass>
void runPass(AbstractContext& context, bool headless, const char* name, Pass&& pass)
{
    if (headless)
    {
        context.checkErrors(std::string("before ") + name);
    }
    pass();
    if (headless)
    {
        context.checkErrors(std::string("in ") + name);
    }
}

} // namespace

Mouse::CursorMode Engine::cursorMode = Mouse::CursorMode::Normal;

Engine::Engine(int width, int height) : Engine(width, height, Params{}) {}

Engine::Engine(int width, int height, const Params& params) : 
    window(width, height, true, params.headless),
    context(std::make_unique<Context>(window)),
    mouse(params.headless ? nullptr : window.getWindow()),
    keyboard(params.headless ? nullptr : window.getWindow()),
    renderer(std::make_unique<RenderSystem>())
{
    if (params.headless)
    {
        mouse.setSimulatedWindowSize(glm::ivec2(width, height));
        screen = Target(TargetSize::fromScale(1.0f), Filter::Nearest, {
            TargetPlane("uScreen", Format::RGBA8, glm::vec4(0.0f), false)
        });
    }

    // until the first passes, assume the image covers the window
    glm::ivec2 windowSize(0);
    framebufferSize(windowSize.x, windowSize.y);
    viewport = Viewport(windowSize, Viewport::KeepDim::Width);

    window.setTitle("Kerfengine");
    MeshServer::loadMeshFromSource("unit", embedded::unit_obj);
    ShaderServer::loadShaderFromSource("default", embedded::default_vert, embedded::default_frag);
    ShaderServer::loadShaderFromSource("text", embedded::text_vert, embedded::text_frag);
    ShaderServer::loadShaderFromSource("present", embedded::present_vert, embedded::present_frag);
    TextureServer::loadTextureFromMemory("white", embedded::white_png, static_cast<int>(embedded::white_png_len));
    SoundServer::init(params.headless);

    // static
    mouse.applyCursor(cursorMode);
}

Engine::~Engine()
{
    context->finish();
    SoundServer::shutdown();
}

void Engine::setCursor(Mouse::CursorMode mode)
{
    cursorMode = mode;
}

Mouse::CursorMode Engine::getCursor()
{
    return cursorMode;
}

void Engine::framebufferSize(int& width, int& height) const
{
    window.getFramebufferSize(width, height);
}

void Engine::setScene(Scene* scene)
{
    this->scene = scene;
}

void Engine::setTitle(const std::string& title)
{
    window.setTitle(title);
}

void Engine::resize(int width, int height)
{
    window.resize(width, height);
    mouse.setSimulatedWindowSize(glm::ivec2(width, height));
}

Mouse& Engine::getMouse()
{
    return mouse;
}

Keyboard& Engine::getKeyboard()
{
    return keyboard;
}

const Viewport& Engine::getViewport() const
{
    return viewport;
}

float Engine::getDeltaTime() const
{
    return deltaTime;
}

float Engine::getFPS() const
{
    return fps;
}

bool Engine::isHeadless() const
{
    return window.isHeadless();
}

void Engine::scenePass(Target output)
{
    int width = 0;
    int height = 0;
    framebufferSize(width, height);
    runPass(*context, isHeadless(), "scenePass", [&] { renderer->scenePass(scene, viewport, width, height, output); });
}

void Engine::postPass(
    Shader* shader,
    std::initializer_list<Target> inputs,
    Target output
)
{
    int width = 0;
    int height = 0;
    framebufferSize(width, height);
    runPass(*context, isHeadless(), "postPass", [&] {
        renderer->postPass(
            scene,
            viewport,
            width,
            height,
            shader,
            std::span<const Target>(inputs.begin(), inputs.end()),
            output
        );
    });
}

void Engine::present(Target color, PresentFit fit, Filter filter)
{
    int width = 0;
    int height = 0;
    framebufferSize(width, height);
    runPass(*context, isHeadless(), "present", [&] {
        renderer->present(*context, viewport, width, height, color, fit, filter, screen);
    });
}

PixelData Engine::readScreen() const
{
    if (!isHeadless())
    {
        throw std::runtime_error(ANSI_RED + "[Engine] readScreen requires a headless engine" + ANSI_RESET);
    }
    return screen.readPlane("uScreen");
}

void Engine::update()
{
    const double now = glfwGetTime();
    const float elapsed = hasPreviousTime ? static_cast<float>(now - previousTime) : 0.0f;
    previousTime = now;
    hasPreviousTime = true;
    update(elapsed);
}

void Engine::update(float dt)
{
    deltaTime = dt;

    // the first frame has no time to count
    if (dt > 0.0f)
    {
        fpsTime += dt;
        ++fpsFrames;
    }
    if (fpsTime >= 0.5f)
    {
        fps = static_cast<float>(fpsFrames) / fpsTime;
        fpsTime = 0.0f;
        fpsFrames = 0;
    }

    mouse.applyCursor(cursorMode);
    if (!isHeadless())
    {
        glfwPollEvents();
    }
    mouse.update();
    keyboard.update();
    SoundServer::update(deltaTime);
    if (scene) scene->update(deltaTime, mouse, viewport);
}

bool Engine::shouldClose() const
{
    return window.shouldClose();
}

void Engine::close() const
{
    window.close();
}

} // namespace kerf
