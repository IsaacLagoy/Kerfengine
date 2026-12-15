#include "TestApp.h"
#include "SceneDump.h"

#include <kerf/kerf.h>

#include <doctest.h>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>


namespace kerf::test {

namespace {

// far outside of any window
const glm::vec2 AWAY(-10000.0f);

Image takeScreen(const Engine& engine)
{
    return Image(engine.readScreen());
}

void checkNotFlat(const Image& image, const std::string& name, const CaptureOptions& options, const std::source_location& where)
{
    if (options.allowFlat || !image.isFlat())
    {
        return;
    }

    const Pixel& pixel = image.pixels.front();
    ADD_FAIL_CHECK_AT(where.file_name(), static_cast<int>(where.line()),
        "capture \"" << name << "\" is one flat color (" << int{ pixel[0] } << ", " << int{ pixel[1] } << ", "
        << int{ pixel[2] } << "), nothing was drawn. Pass { .allowFlat = true } if that is right.");
}

} // namespace

TestRun& testRun()
{
    static TestRun run;
    return run;
}

Engine& sharedEngine()
{
    TestRun& run = testRun();
    if (!run.engine)
    {
        run.engine = std::make_unique<Engine>(800, 600, Engine::Params{ .headless = true });

        // test cases may load the same files again
        TextureServer::setDuplicatePolicy(TextureServer::DuplicatePolicy::Ignore);
        FontServer::setDuplicatePolicy(FontServer::DuplicatePolicy::Ignore);
        SoundServer::setDuplicatePolicy(SoundServer::DuplicatePolicy::Ignore);
        MeshGeometryServer::setDuplicatePolicy(MeshGeometryServer::DuplicatePolicy::Ignore);
    }
    return *run.engine;
}

// ------------------------------------------------------------
// TestMouse
// ------------------------------------------------------------

TestMouse::TestMouse(TestApp& app) : app(app)
{
    state.position = AWAY;
}

void TestMouse::moveTo(const glm::vec3& world, int frames)
{
    const glm::vec2 start = state.position;
    for (int i = 1; i <= frames; ++i)
    {
        // looked up again each frame, the camera may move too
        const AbstractCamera& camera = *app.scene.getCamera();
        const glm::vec2 end = camera.worldToScreen(app.engine.getViewport(), world);
        state.position = start == AWAY ? end : glm::mix(start, end, static_cast<float>(i) / static_cast<float>(frames));
        app.engine.getMouse().simulate(state);
        app.step();
    }
}

void TestMouse::moveTo(const glm::vec2& world, int frames)
{
    moveTo(glm::vec3(world, 0.0f), frames);
}

void TestMouse::leave()
{
    state.position = AWAY;
    app.engine.getMouse().simulate(state);
    app.step();
}

void TestMouse::press(int button)
{
    set(button, true);
}

void TestMouse::release(int button)
{
    set(button, false);
}

void TestMouse::click(const glm::vec3& world)
{
    moveTo(world);
    press();
    release();
}

void TestMouse::click(const glm::vec2& world)
{
    click(glm::vec3(world, 0.0f));
}

void TestMouse::drag(const glm::vec3& from, const glm::vec3& to, int frames)
{
    moveTo(from);
    press();
    moveTo(to, frames);
    release();
}

void TestMouse::drag(const glm::vec2& from, const glm::vec2& to, int frames)
{
    drag(glm::vec3(from, 0.0f), glm::vec3(to, 0.0f), frames);
}

void TestMouse::set(int button, bool pressed)
{
    switch (button)
    {
        case GLFW_MOUSE_BUTTON_LEFT: state.left = pressed; break;
        case GLFW_MOUSE_BUTTON_RIGHT: state.right = pressed; break;
        case GLFW_MOUSE_BUTTON_MIDDLE: state.middle = pressed; break;
        default: throw std::invalid_argument("the engine only reads the left, right and middle buttons");
    }
    app.engine.getMouse().simulate(state);
    app.step();
}

// ------------------------------------------------------------
// TestKeyboard
// ------------------------------------------------------------

TestKeyboard::TestKeyboard(TestApp& app) : app(app) {}

void TestKeyboard::press(int key)
{
    app.engine.getKeyboard().simulate(key, true);
    app.step();
}

void TestKeyboard::release(int key)
{
    app.engine.getKeyboard().simulate(key, false);
    app.step();
}

void TestKeyboard::tap(int key)
{
    press(key);
    release(key);
}

// ------------------------------------------------------------
// TestApp
// ------------------------------------------------------------

TestApp::TestApp() : TestApp(Params{}) {}

TestApp::TestApp(const Params& params) :
    dt(params.dt),
    exceptions(std::uncaught_exceptions()),
    engine(sharedEngine()),
    camera(*new Camera2d(OrthographicProjection(params.zoom))),
    color(TargetSize::fromScale(1.0f), Filter::Linear, { TargetPlane("uColor", Format::RGBA8, params.background, true) }),
    mouse(*this),
    keyboard(*this)
{
    // forget the size and input of the previous test
    engine.resize(params.size.x, params.size.y);
    Engine::setCursor(Mouse::CursorMode::Normal);
    engine.getMouse().simulate(mouse.state);
    engine.getKeyboard().clearSimulated();
    engine.setScene(nullptr);
    engine.update(0.0f);
    engine.update(0.0f);

    scene.addNode(&camera);
    scene.setCamera(&camera);
    engine.setScene(&scene);

    // the passes replace the viewport of the previous test
    draw();
}

TestApp::~TestApp()
{
    if (testRun().failed || std::uncaught_exceptions() > exceptions)
    {
        saveFailure();
    }
    engine.setScene(nullptr);
}

Mesh* TestApp::quad()
{
    static Mesh* mesh = [] {
        ObjServer::loadMesh("test quad", "resources/mesh/quad.obj");
        return ObjServer::getMesh("test quad");
    }();
    return mesh;
}

Material* TestApp::white()
{
    static Material material(TextureServer::getTexture("white"));
    return &material;
}

// ------------------------------------------------------------
// Time
// ------------------------------------------------------------

void TestApp::step(int frames)
{
    for (int i = 0; i < frames; ++i)
    {
        engine.update(dt);
        ++frame;
        if (onFrame)
        {
            onFrame(dt);
        }
        draw();
    }
}

void TestApp::stepTo(float seconds)
{
    const int target = static_cast<int>(std::lround(seconds / dt));
    if (target < frame)
    {
        throw std::invalid_argument(
            "cannot step back to " + std::to_string(seconds) + " s, already at " + std::to_string(getTime()) + " s");
    }
    step(target - frame);
}

int TestApp::getFrame() const
{
    return frame;
}

float TestApp::getTime() const
{
    return static_cast<float>(frame) * dt;
}

void TestApp::draw()
{
    if (onRender)
    {
        onRender();
        return;
    }
    engine.scenePass(color);
    engine.present(color);
}

// ------------------------------------------------------------
// Images
// ------------------------------------------------------------

Image TestApp::grab()
{
    draw();
    return takeScreen(engine);
}

glm::vec4 TestApp::pixel(const glm::vec2& world)
{
    draw();
    const PixelData screen = engine.readScreen();
    const glm::ivec2 position(glm::floor(camera.worldToScreen(engine.getViewport(), world)));
    if (position.x < 0 || position.y < 0 || position.x >= screen.width || position.y >= screen.height)
    {
        throw std::out_of_range("pixel position is outside of the window");
    }
    return screen.at(position.x, position.y);
}

Image TestApp::capture(const std::string& name, const CaptureOptions& options, const std::source_location& where)
{
    Image image = grab();
    const std::filesystem::path path = testRun().outputFolder / (name + ".png");
    image.save(path);
    std::cout << "captured " << path.string() << std::endl;
    checkNotFlat(image, name, options, where);
    return image;
}

Image TestApp::captureSheet(const std::string& name, const std::vector<float>& times, const CaptureOptions& options, const std::source_location& where)
{
    std::vector<Image> frames;
    for (float time : times)
    {
        stepTo(time);
        frames.push_back(grab());
        checkNotFlat(frames.back(), name + " at " + std::to_string(time) + " s", options, where);
    }

    Image sheet = tileImages(frames);
    const std::filesystem::path path = testRun().outputFolder / (name + ".png");
    sheet.save(path);
    std::cout << "captured " << path.string() << " at";
    for (float time : times)
    {
        std::cout << " " << time;
    }
    std::cout << " s" << std::endl;
    return sheet;
}

void TestApp::checkGolden(const std::string& name, const CaptureOptions& options, const std::source_location& where)
{
    const Image actual = grab();
    checkNotFlat(actual, name, options, where);

    const std::filesystem::path golden = testRun().goldenFolder / (name + ".png");
    const std::filesystem::path output = testRun().outputFolder;
    const int line = static_cast<int>(where.line());

    const char* update = std::getenv("KERF_UPDATE_GOLDEN");
    if (update && std::string(update) == "1")
    {
        actual.save(golden);
        std::cout << "updated " << golden.string() << std::endl;
        return;
    }

    const std::filesystem::path actualPath = output / (name + ".actual.png");
    if (!std::filesystem::exists(golden))
    {
        actual.save(actualPath);
        ADD_FAIL_CHECK_AT(where.file_name(), line,
            "no reference image \"" << name << "\" yet\n  actual:     " << actualPath.string()
            << "\n  if it looks right, save it with KERF_UPDATE_GOLDEN=1");
        return;
    }

    const ImageComparison result = compareImages(Image::load(golden), actual, options.tolerance);
    if (result.matches)
    {
        CHECK(result.matches);
        return;
    }

    actual.save(actualPath);
    std::string reason = "different size";
    std::string difference;
    if (result.sameSize)
    {
        const std::filesystem::path differencePath = output / (name + ".difference.png");
        result.difference.save(differencePath);
        reason = std::to_string(result.differentPixels) + " of " + std::to_string(actual.pixels.size())
            + " pixels differ, by up to " + std::to_string(result.largestDifference) + " of 255";
        difference = "\n  difference: " + differencePath.string();
    }
    ADD_FAIL_CHECK_AT(where.file_name(), line,
        "image \"" << name << "\" changed: " << reason << "\n  expected:   " << golden.string()
        << "\n  actual:     " << actualPath.string() << difference);
}

std::string TestApp::dump() const
{
    return dumpScene(scene, engine.getViewport());
}

// Runs in the destructor, so it must not throw or draw. Materials of the test may already be gone.
void TestApp::saveFailure() const
{
    try
    {
        std::string name = "failed_";
        for (char c : testRun().testCase)
        {
            name += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
        }

        std::cout << "state at " << getTime() << " s, frame " << frame << "\n" << dump();
        if (frame > 0)
        {
            const std::filesystem::path path = testRun().outputFolder / (name + ".png");
            takeScreen(engine).save(path);
            std::cout << "last frame: " << path.string() << "\n";
        }
        std::cout << std::flush;
    }
    catch (const std::exception& error)
    {
        std::cerr << "could not save the failed state: " << error.what() << std::endl;
    }
}

} // namespace kerf::test
