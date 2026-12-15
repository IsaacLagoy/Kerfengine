#pragma once

#include "Image.h"

#include <kerf/Engine.h>
#include <kerf/node/camera/Camera2d.h>
#include <kerf/render/pipeline/Target.h>
#include <kerf/scene/Scene.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <source_location>
#include <string>
#include <vector>


namespace kerf {
class Material;
class Mesh;
}

namespace kerf::test {

class TestApp;

// The engine keeps its resources in static servers, so each test program shares one.
Engine& sharedEngine();

// ------------------------------------------------------------
// Simulated input
// ------------------------------------------------------------

// Every call runs at least one frame, so the scene always reacts before the next call.
// Positions are in world space, 2d ones are on the z = 0 plane.
class TestMouse {
    friend class TestApp;

private:
    TestApp& app;
    Mouse::State state;

public:
    // moves straight across the screen
    void moveTo(const glm::vec3& world, int frames = 1);
    void moveTo(const glm::vec2& world, int frames = 1);
    void leave();

    void press(int button = GLFW_MOUSE_BUTTON_LEFT);
    void release(int button = GLFW_MOUSE_BUTTON_LEFT);

    void click(const glm::vec3& world);
    void click(const glm::vec2& world);
    void drag(const glm::vec3& from, const glm::vec3& to, int frames = 8);
    void drag(const glm::vec2& from, const glm::vec2& to, int frames = 8);

private:
    explicit TestMouse(TestApp& app);
    void set(int button, bool pressed);
};

class TestKeyboard {
    friend class TestApp;

private:
    TestApp& app;

public:
    void press(int key);
    void release(int key);
    void tap(int key);

private:
    explicit TestKeyboard(TestApp& app);
};

// ------------------------------------------------------------
// TestApp
// ------------------------------------------------------------

struct CaptureOptions {
    // a single flat color usually means nothing was drawn, so it fails unless allowed
    bool allowFlat = false;
    ImageTolerance tolerance = {};
};

/**
 * @brief A headless game loop with a scene, a camera and simulated input
 *
 * time only moves when the test steps it, so every run gives the same frames
 * if a check fails, the last frame and the scene are saved to the output folder
 */
class TestApp {
public:
    struct Params {
        glm::ivec2 size = glm::ivec2(800, 600);
        float zoom = 1.0f;
        float dt = 1.0f / 60.0f;
        glm::vec4 background = glm::vec4(0.12f, 0.12f, 0.14f, 1.0f);
    };

private:
    float dt;
    int frame = 0;
    int exceptions;

public:
    Engine& engine;

    // a node of the scene, which deletes it
    Camera2d& camera;
    Scene scene;
    Target color;
    TestMouse mouse;
    TestKeyboard keyboard;

    // game logic, runs after each update
    std::function<void(float dt)> onFrame;

    // replaces the default scenePass and present
    std::function<void()> onRender;

public:
    TestApp();
    explicit TestApp(const Params& params);
    ~TestApp();

    TestApp(const TestApp&) = delete;
    TestApp& operator=(const TestApp&) = delete;

    // shared resources for simple shapes, the quad spans +-1
    static Mesh* quad();
    static Material* white();

    // ------------------------------------------------------------
    // Time
    // ------------------------------------------------------------

    void step(int frames = 1);

    // runs until the given time since the start
    void stepTo(float seconds);

    int getFrame() const;
    float getTime() const;

    // ------------------------------------------------------------
    // Images, all drawn fresh from the current scene
    // ------------------------------------------------------------

    Image grab();

    // color of the window at a world position
    glm::vec4 pixel(const glm::vec2& world);

    // saves name.png to the output folder and prints its path
    Image capture(
        const std::string& name,
        const CaptureOptions& options = {},
        const std::source_location& where = std::source_location::current()
    );

    // steps to each time and saves all frames as one image, left to right and then down
    Image captureSheet(
        const std::string& name,
        const std::vector<float>& times,
        const CaptureOptions& options = {},
        const std::source_location& where = std::source_location::current()
    );

    // compares the window with tests/golden, a mismatch prints the expected, actual and difference images
    // run with KERF_UPDATE_GOLDEN=1 to write the reference instead
    void checkGolden(
        const std::string& name,
        const CaptureOptions& options = {},
        const std::source_location& where = std::source_location::current()
    );

    // see dumpScene
    std::string dump() const;

private:
    void draw();
    void saveFailure() const;
};

// ------------------------------------------------------------
// Set up by the harness main
// ------------------------------------------------------------

struct TestRun {
    // named after the test program
    std::filesystem::path outputFolder;
    std::filesystem::path goldenFolder;

    std::string testCase;
    int testCases = 0;
    bool failed = false;

    std::unique_ptr<Engine> engine;
};

TestRun& testRun();

} // namespace kerf::test
