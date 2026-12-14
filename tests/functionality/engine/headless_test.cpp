#include "Harness.h"

#include <kerf/shared/Files.h>

#include <cstdint>
#include <fstream>

using namespace kerf;
using namespace kerf::test;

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

TEST_CASE("the screen shows letterbox bars and the mouse follows them")
{
    // a square image centered in a wide window
    TestApp app({ .size = glm::ivec2(400, 200) });
    const Target square(TargetSize::fromPixels(64, 64), Format::RGBA8, Filter::Nearest, "uColor");
    app.onRender = [&] {
        app.engine.scenePass(square);
        app.engine.present(square, PresentFit::Letterboy, Filter::Nearest);
    };
    app.scene.addNode(makeSquare(RED));

    Button* button = new Button({ .position = glm::vec2(0.9f, 0.9f), .collider = Collider2D::box(0.2f, 0.2f) });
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

    Engine::setCursor(CursorMode::Captured);
    app.step();
    app.mouse.moveTo(glm::vec2(5.0f, 0.0f));
    CHECK(mouse.getVirtual());
    CHECK(mouse.getPosition() == near(glm::vec2(400.0f, 100.0f), 0.01f));

    // the real cursor is put where the virtual one was
    Engine::setCursor(CursorMode::Normal);
    app.step();
    CHECK(!mouse.getVirtual());
    CHECK(mouse.getPosition() == near(glm::vec2(400.0f, 100.0f), 0.01f));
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
