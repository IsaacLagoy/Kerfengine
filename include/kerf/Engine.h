#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <kerf/input/Mouse.h>
#include <kerf/input/Keyboard.h>
#include <kerf/render/pipeline/Target.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/render/shared/Window.h>
#include <initializer_list>
#include <memory>
#include <string>


namespace kerf {

class Scene;
class Shader;
class RenderSystem;
class AbstractContext;

class Engine {
public:
    struct Params {
        // no visible window, sound device or real input, for tests and captures
        // also throws on OpenGL errors after each pass
        bool headless = false;
    };

private:
    // the context draws to the window, so it is made after and destroyed before it
    Window window;
    std::unique_ptr<AbstractContext> context;
    Mouse mouse;
    Keyboard keyboard;
    std::unique_ptr<RenderSystem> renderer;
    Scene* scene = nullptr;

    // what the last scenePass drew and where present put it
    Viewport viewport;

    double previousTime = 0.0;
    float deltaTime = 0.0f;
    bool hasPreviousTime = false;

    // frames and seconds since fps was last averaged
    int fpsFrames = 0;
    float fpsTime = 0.0f;
    float fps = 0.0f;

    // what a window would show, only set when headless
    Target screen;

    static Mouse::CursorMode cursorMode;

public:
    Engine(int width, int height);
    Engine(int width, int height, const Params& params);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) = delete;
    Engine& operator=(Engine&&) = delete;

    void setScene(Scene* scene);
    void setTitle(const std::string& title);
    void resize(int width, int height);


    Mouse& getMouse();
    Keyboard& getKeyboard();

    // converts between the window and the world together with a camera
    // when a frame has several scene passes it is for the last one
    const Viewport& getViewport() const;

    float getDeltaTime() const;

    // averaged over half a second, 0 until then
    float getFPS() const;
    bool isHeadless() const;

    void scenePass(Target output);
    void postPass( Shader* shader, std::initializer_list<Target> inputs, Target output);
    void present( Target color, PresentFit fit = PresentFit::Stretch, Filter filter = Filter::Linear);

    // what was last presented, headless only
    PixelData readScreen() const;

    // the first uses the time since the last update, the second a fixed step in seconds
    void update();
    void update(float dt);
    bool shouldClose() const;
    void close() const;

    static void setCursor(Mouse::CursorMode mode);
    static Mouse::CursorMode getCursor();

private:
    void framebufferSize(int& width, int& height) const;

};

} // namespace kerf
