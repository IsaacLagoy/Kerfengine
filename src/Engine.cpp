#include <kerf/Engine.h>

#include "render/pipeline/RenderPasses.h"

#include <kerf/scene/Scene.h>
#include <kerf/resource/ObjServer.h>
#include <kerf/resource/ShaderServer.h>
#include <kerf/resource/SoundServer.h>
#include <kerf/resource/TextureServer.h>
#include <kerf/shared/Const.h>
#include "EmbeddedShaders.h"
#include "EmbeddedMeshes.h"
#include "EmbeddedImages.h"

#include <span>
#include <stdexcept>
#include <string>


namespace kerf {

namespace {

const char* errorName(GLenum error)
{
    switch (error)
    {
        case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
        default: return "unknown error";
    }
}

// takes every pending error so one failure does not repeat in the next check
std::string takeErrors()
{
    std::string errors;
    for (int i = 0; i < 16; ++i)
    {
        const GLenum error = glGetError();
        if (error == GL_NO_ERROR)
        {
            break;
        }
        errors += std::string(errors.empty() ? "" : ", ") + errorName(error);
    }
    return errors;
}

void throwOnErrors(const std::string& where)
{
    const std::string errors = takeErrors();
    if (!errors.empty())
    {
        throw std::runtime_error(ANSI_RED + "[Engine] OpenGL error " + where + ": " + errors + ANSI_RESET);
    }
}

// runs a pass, when checked it tells errors from the pass apart from older ones
template <typename Pass>
void runPass(bool checked, const char* name, Pass&& pass)
{
    if (checked)
    {
        throwOnErrors(std::string("before ") + name);
    }
    pass();
    if (checked)
    {
        throwOnErrors(std::string("in ") + name);
    }
}

} // namespace

CursorMode Engine::cursorMode = CursorMode::Normal;

Engine::Engine(int width, int height) : Engine(width, height, Params{}) {}

Engine::Engine(int width, int height, const Params& params) : 
    context(width, height, true, params.headless), 
    mouse(params.headless ? nullptr : context.getWindow()),
    keyboard(params.headless ? nullptr : context.getWindow()),
    renderer(std::make_unique<RenderSystem>())
{
    if (params.headless)
    {
        // loading OpenGL can leave errors behind
        takeErrors();
        mouse.setSimulatedWindowSize(glm::ivec2(width, height));
        screen = Target(TargetSize::fromScale(1.0f), Filter::Nearest, {
            TargetPlane("uScreen", Format::RGBA8, glm::vec4(0.0f), false)
        });
    }

    context.setTitle("Kerfengine");
    context.setClearColor(glm::vec4(0.12f, 0.12f, 0.14f, 1.0f));
    ObjServer::loadMeshFromSource("unit", embedded::unit_obj);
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
    SoundServer::shutdown();
}

void Engine::setCursor(CursorMode mode)
{
    cursorMode = mode;
}

CursorMode Engine::getCursor()
{
    return cursorMode;
}

void Engine::framebufferSize(int& width, int& height) const
{
    context.getFramebufferSize(width, height);
}

void Engine::setScene(Scene* scene)
{
    this->scene = scene;
}

void Engine::setClearColor(const glm::vec4& color)
{
    context.setClearColor(color);
}

void Engine::setTitle(const std::string& title)
{
    context.setTitle(title);
}

void Engine::resize(int width, int height)
{
    context.resize(width, height);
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

float Engine::getDeltaTime() const
{
    return deltaTime;
}

bool Engine::isHeadless() const
{
    return context.isHeadless();
}

void Engine::scenePass(Target output)
{
    int width = 0;
    int height = 0;
    framebufferSize(width, height);
    runPass(isHeadless(), "scenePass", [&] { renderer->scenePass(scene, width, height, output); });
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
    runPass(isHeadless(), "postPass", [&] {
        renderer->postPass(
            scene,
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
    runPass(isHeadless(), "present", [&] {
        renderer->present(context, scene, width, height, color, fit, filter, screen);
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

    mouse.applyCursor(cursorMode);
    if (!isHeadless())
    {
        glfwPollEvents();
    }
    mouse.update();
    keyboard.update();
    SoundServer::update(deltaTime);
    if (scene) scene->update(deltaTime, mouse);
}

bool Engine::shouldClose() const
{
    return context.shouldClose();
}

void Engine::close() const
{
    context.close();
}

} // namespace kerf
