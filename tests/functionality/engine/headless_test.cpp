#include "Harness.h"

#include <kerf/render/gl/Context.h>
#include <kerf/shared/Files.h>

#include <cstdint>
#include <fstream>
#include <type_traits>

using namespace kerf;
using namespace kerf::test;

// contexts are used and deleted through the interface
static_assert(std::is_convertible_v<Context*, AbstractContext*>);
static_assert(std::has_virtual_destructor_v<AbstractContext>);

namespace {

const glm::vec4 RED(1.0f, 0.0f, 0.0f, 1.0f);
const glm::vec4 BLACK(0.0f, 0.0f, 0.0f, 1.0f);

Model2d* makeSquare(const glm::vec4& color, float size = 1.0f)
{
    return new Model2d({
        .scale = glm::vec2(size),
        .color = color,
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
    });
}

// moves right at two units per second
class Mover : public Node2d {
public:
    void update(float dt) override
    {
        setX(getX() + 2.0f * dt);
        Node2d::update(dt);
    }
};

// a model whose draw makes an invalid OpenGL call
class BrokenModel : public Node2d {
protected:
    void draw(const glm::mat4& viewProjection) override
    {
        (void) viewProjection;
        glEnable(0xFFFF);
    }
};

// one second of silence, 8 bit mono
std::string writeSilence()
{
    constexpr std::uint32_t RATE = 8000;
    const std::string path = (Files::executableDirectory() / "silence.wav").string();
    std::ofstream file(path, std::ios::binary);
    const auto put = [&](std::uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i)
        {
            file.put(static_cast<char>(value >> (8 * i)));
        }
    };

    file << "RIFF";
    put(36 + RATE, 4);
    file << "WAVEfmt ";
    put(16, 4);
    put(1, 2);
    put(1, 2);
    put(RATE, 4);
    put(RATE, 4);
    put(1, 2);
    put(8, 2);
    file << "data";
    put(RATE, 4);
    file << std::string(RATE, static_cast<char>(128));
    return path;
}

} // namespace

TEST_CASE("the engine runs without a visible window")
{
    Engine& engine = sharedEngine();
    CHECK(engine.isHeadless());
    CHECK(!engine.shouldClose());
    CHECK(glfwGetWindowAttrib(glfwGetCurrentContext(), GLFW_VISIBLE) == GLFW_FALSE);
    CHECK(glfwGetWindowAttrib(glfwGetCurrentContext(), GLFW_FOCUSED) == GLFW_FALSE);
}

TEST_CASE("a fixed update moves the scene by exactly that time")
{
    TestApp app;
    Mover* mover = new Mover();
    app.scene.addNode(mover);

    app.engine.update(0.25f);
    CHECK(app.engine.getDeltaTime() == 0.25f);
    CHECK(mover->getX() == near(0.5f));
}

TEST_CASE("fps is averaged over half a second")
{
    // the engine is shared, so finish any average started by another test
    TestApp app;
    app.engine.update(0.5f);

    for (int i = 0; i < 4; ++i)
    {
        app.engine.update(0.125f);
    }
    CHECK(app.engine.getFPS() == near(8.0f));

    // keeps the last average until the next one is ready
    app.engine.update(0.25f);
    CHECK(app.engine.getFPS() == near(8.0f));

    // uneven frames are averaged, and frames without time are not counted
    app.engine.update(0.0f);
    app.engine.update(0.125f);
    app.engine.update(0.125f);
    CHECK(app.engine.getFPS() == near(6.0f));
}

TEST_CASE("the screen has the requested size, not the display's")
{
    TestApp app({ .size = glm::ivec2(320, 200) });
    app.step();
    CHECK(app.engine.readScreen().width == 320);
    CHECK(app.engine.readScreen().height == 200);

    app.engine.resize(100, 50);
    app.step();
    CHECK(app.color.width() == 100);
    CHECK(app.engine.readScreen().width == 100);
    CHECK(app.engine.readScreen().height == 50);
}

TEST_CASE("the screen shows pillarbox bars and the mouse follows them")
{
    // a square image centered in a wide window
    TestApp app({ .size = glm::ivec2(400, 200) });
    const Target square(TargetSize::fromPixels(64, 64), Format::RGBA8, Filter::Nearest, "uColor");
    app.onRender = [&] {
        app.engine.scenePass(square);
        app.engine.present(square, PresentFit::Pillarbox, Filter::Nearest);
    };
    app.scene.addNode(makeSquare(RED));

    Button* button = new Button({ .position = glm::vec2(0.9f, 0.9f), .surface = std::make_shared<BoxSurface>(glm::vec3(0.2f, 0.2f, 0.0f)) });
    app.scene.addNode(button);
    app.step();

    const PixelData screen = app.engine.readScreen();
    CHECK(screen.at(50, 100) == near(BLACK, 0.01f));
    CHECK(screen.at(200, 100) == near(RED, 0.01f));
    CHECK(screen.at(350, 100) == near(BLACK, 0.01f));

    app.mouse.moveTo(glm::vec2(0.9f, 0.9f));
    CHECK(button->getIsHovered());
    CHECK(app.engine.getMouse().getPosition() == near(glm::vec2(290.0f, 10.0f), 0.01f));
}

TEST_CASE("fit targets keep one side and show more of the other")
{
    // the fixed side is 100 pixels and 2 world units, whatever the window's shape
    for (bool fitWidth : { true, false })
    {
        TestApp app;
        const Target target(
            fitWidth ? TargetSize::fitWidth(100) : TargetSize::fitHeight(100),
            Format::RGBA8, Filter::Nearest, "uColor"
        );
        app.onRender = [&] {
            app.engine.scenePass(target);
            app.engine.present(target, PresentFit::Stretch, Filter::Nearest);
        };
        app.scene.addNode(makeSquare(RED, 0.25f));

        for (const glm::ivec2& window : { glm::ivec2(400, 200), glm::ivec2(200, 400), glm::ivec2(300, 300) })
        {
            CAPTURE(fitWidth);
            CAPTURE(window.x);
            app.engine.resize(window.x, window.y);
            app.step();

            const float aspect = static_cast<float>(window.x) / static_cast<float>(window.y);
            const glm::vec2 view = fitWidth ? glm::vec2(1.0f, 1.0f / aspect) : glm::vec2(aspect, 1.0f);
            CHECK(target.width() == static_cast<int>(100.0f * view.x));
            CHECK(target.height() == static_cast<int>(100.0f * view.y));
            CHECK(app.camera.getWindowCorners(app.engine.getViewport()).at("topRight") == near(view, 1e-4f));

            // the square is not distorted, there are no bars and the mouse lines up
            const PixelData image = target.readPlane("uColor");
            const glm::ivec2 center(image.width / 2, image.height / 2);
            for (const glm::ivec2& side : { glm::ivec2(1, 0), glm::ivec2(0, 1) })
            {
                const glm::ivec2 inside = center + side * 10;
                const glm::ivec2 outside = center + side * 15;
                CHECK(image.at(inside.x, inside.y) == near(RED, 0.01f));
                CHECK(image.at(outside.x, outside.y) != near(RED, 0.01f));
            }
            CHECK(app.engine.readScreen().at(0, 0) != near(BLACK, 0.01f));
            app.mouse.moveTo(view * 0.5f);
            CHECK(app.engine.getMouse().getPosition() == near(glm::vec2(window) * glm::vec2(0.75f, 0.25f), 0.01f));
        }
    }

    CHECK_THROWS(Target(TargetSize::fitWidth(0), Format::RGBA8, Filter::Nearest, "uColor"));
    CHECK_THROWS(Target(TargetSize::fitHeight(-1), Format::RGBA8, Filter::Nearest, "uColor"));
}

TEST_CASE("reading a plane keeps what was drawn")
{
    // every plane clears before it is drawn to
    const Target target(TargetSize::fromPixels(8, 8), Filter::Nearest, {
        TargetPlane("uColor", Format::RGBA8),
        TargetPlane("uNormal", Format::RGB16F),
        TargetPlane("uDepth", Format::Depth24)
    });
    TestApp app({ .size = glm::ivec2(8) });

    // covers the top right quarter
    Model2d* square = makeSquare(RED);
    square->setPosition(glm::vec2(1.0f));
    app.scene.addNode(square);
    app.engine.scenePass(target);

    for (int i = 0; i < 2; ++i)
    {
        const PixelData color = target.readPlane("uColor");
        CHECK(color.at(7, 0) == near(RED, 0.01f));
        CHECK(color.at(0, 0) == near(glm::vec4(0.0f), 0.01f));
        CHECK(color.at(7, 7) == near(glm::vec4(0.0f), 0.01f));
        CHECK(target.readPlane("uNormal").at(7, 0) == near(glm::vec4(0.0f, 0.0f, 1.0f, 1.0f), 0.01f));
        CHECK(target.readPlane("uDepth").at(7, 0).r == near(0.5f, 0.01f));
        CHECK(target.readPlane("uDepth").at(0, 0).r == 1.0f);
    }
    CHECK_THROWS(target.readPlane("missing"));

    const Target ids(TargetSize::fromPixels(4, 4), Filter::Nearest, {
        TargetPlane("uId", Format::UnsignedInt8, glm::vec4(7.0f), true)
    });
    ids.ensureSize(4, 4);
    ids.clearPlane("uId");
    CHECK(ids.readPlane("uId").at(2, 2).r == 7.0f);
}

TEST_CASE("OpenGL errors name the pass they came from")
{
    TestApp app;
    app.scene.addNode(new BrokenModel());
    CHECK_THROWS_WITH(app.engine.scenePass(app.color), doctest::Contains("in scenePass: GL_INVALID_ENUM"));

    // left over from code between the passes
    glEnable(0xFFFF);
    CHECK_THROWS_WITH(app.engine.present(app.color), doctest::Contains("before present: GL_INVALID_ENUM"));

    // reported once
    CHECK_NOTHROW(app.engine.present(app.color));
}

TEST_CASE("simulated keys and buttons have edges")
{
    TestApp app;
    Keyboard& keyboard = app.engine.getKeyboard();
    app.keyboard.press(GLFW_KEY_SPACE);
    CHECK(keyboard.getDown(GLFW_KEY_SPACE));
    CHECK(keyboard.getPressed(GLFW_KEY_SPACE));
    CHECK(!keyboard.getPressed(GLFW_KEY_A));
    app.step();
    CHECK(!keyboard.getDown(GLFW_KEY_SPACE));
    CHECK(keyboard.getPressed(GLFW_KEY_SPACE));
    app.keyboard.release(GLFW_KEY_SPACE);
    CHECK(keyboard.getUp(GLFW_KEY_SPACE));
    CHECK(!keyboard.getPressed(GLFW_KEY_SPACE));

    Mouse& mouse = app.engine.getMouse();
    app.mouse.press(GLFW_MOUSE_BUTTON_RIGHT);
    CHECK(mouse.getRightDown());
    CHECK(!mouse.getLeftPressed());
    app.mouse.release(GLFW_MOUSE_BUTTON_RIGHT);
    CHECK(mouse.getRightUp());
}

TEST_CASE("a captured cursor stays in the window")
{
    TestApp app({ .size = glm::ivec2(400, 200) });
    Mouse& mouse = app.engine.getMouse();
    app.mouse.moveTo(glm::vec2(0.0f));
    CHECK(mouse.getPosition() == near(glm::vec2(200.0f, 100.0f), 0.01f));

    Engine::setCursor(Mouse::CursorMode::Captured);
    app.step();
    app.mouse.moveTo(glm::vec2(5.0f, 0.0f));
    CHECK(mouse.getVirtual());
    CHECK(mouse.getPosition() == near(glm::vec2(400.0f, 100.0f), 0.01f));

    // the real cursor is put where the virtual one was
    Engine::setCursor(Mouse::CursorMode::Normal);
    app.step();
    CHECK(!mouse.getVirtual());
    CHECK(mouse.getPosition() == near(glm::vec2(400.0f, 100.0f), 0.01f));
}

TEST_CASE("an invalid cursor mode is rejected")
{
    Mouse mouse(nullptr);
    mouse.applyCursor(Mouse::CursorMode::Captured);
    CHECK_THROWS_AS(mouse.applyCursor(Mouse::CursorMode::Invalid), std::runtime_error);
    CHECK(mouse.getAppliedCursor() == Mouse::CursorMode::Captured);
    CHECK(mouse.getVirtual());
}

TEST_CASE("sounds follow the simulated time")
{
    TestApp app;
    SoundServer::loadSound("silence", writeSilence());
    Sound sound = SoundServer::play("silence");
    app.stepTo(0.9f);
    CHECK(sound.isPlaying());
    app.stepTo(1.1f);
    CHECK(!sound.isPlaying());
}
