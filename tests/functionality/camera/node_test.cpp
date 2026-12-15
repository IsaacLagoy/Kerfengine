#include "Harness.h"

#include <glm/gtc/matrix_transform.hpp>

#include <stdexcept>
#include <type_traits>

using namespace kerf;
using namespace kerf::test;

static_assert(std::is_base_of_v<Node2d, Camera2d> && std::is_base_of_v<AbstractCamera, Camera2d>);
static_assert(std::is_base_of_v<Node3d, Camera3d> && std::is_base_of_v<AbstractCamera, Camera3d>);
static_assert(!std::is_base_of_v<Node2d, Camera3d>);

// only the 2d and 3d versions can be made, and they can be deleted as either base
static_assert(!std::is_constructible_v<AbstractCamera, Node3d&, const Projection&>);
static_assert(std::has_virtual_destructor_v<AbstractCamera>);

// nothing turns into a camera silently
static_assert(!std::is_convertible_v<const OrthographicProjection&, Camera2d>);
static_assert(!std::is_convertible_v<const OrthographicProjection&, Camera3d>);
static_assert(!std::is_convertible_v<const Camera2d::Params&, Camera2d>);
static_assert(!std::is_convertible_v<const Camera3d::Params&, Camera3d>);

// leaving out the projection does not compile
static_assert(!std::is_default_constructible_v<Camera2d::Params> && !std::is_default_constructible_v<Camera3d::Params>);

namespace {

const glm::vec4 RED(1.0f, 0.0f, 0.0f, 1.0f);
const glm::vec4 GREEN(0.0f, 1.0f, 0.0f, 1.0f);
const glm::vec3 X_AXIS(1.0f, 0.0f, 0.0f);
const glm::vec3 Y_AXIS(0.0f, 1.0f, 0.0f);
const glm::vec3 Z_AXIS(0.0f, 0.0f, 1.0f);
const float FOV = glm::radians(60.0f);

template <typename T>
T* makeCamera()
{
    return new T(OrthographicProjection(1.0f));
}

Model2d* makeSquare(const glm::vec2& position, const glm::vec4& color)
{
    return new Model2d({
        .position = position,
        .scale = glm::vec2(0.1f),
        .color = color,
        .mesh = TestApp::quad(),
        .material = TestApp::white()
    });
}

bool isInfinite(const glm::vec2& point)
{
    return glm::all(glm::isinf(point));
}

} // namespace

TEST_CASE_TEMPLATE("cameras start where they frame layer 0 or where they are told", T, Camera2d, Camera3d)
{
    const PerspectiveProjection projection(FOV);
    const T framed(projection);
    CHECK(framed.getPosition() == glm::vec3(0.0f, 0.0f, projection.getFramingZ(1.0f)));

    // the node is the camera itself
    CHECK(&framed.getNode() == &framed);
    const T placed({ .projection = projection });
    CHECK(placed.getPosition() == glm::vec3(0.0f));
    CHECK(placed.getScale() == glm::vec3(1.0f));
    CHECK(placed.getRotation() == glm::quat(1.0f, 0.0f, 0.0f, 0.0f));
    CHECK(dynamic_cast<const PerspectiveProjection*>(&placed.getProjection()));
}

TEST_CASE("camera params set every field")
{
    const Camera2d flat({
        .position = glm::vec2(1.0f, 2.0f),
        .radians = 0.5f,
        .scale = glm::vec2(3.0f, 4.0f),
        .layer = 5.0f,
        .projection = OrthographicProjection(0.5f, -2.0f, 7.0f),
    });
    CHECK(flat.getPosition() == glm::vec3(1.0f, 2.0f, 5.0f));
    CHECK(flat.getRadians() == near(0.5f));
    CHECK(flat.getScale() == glm::vec3(3.0f, 4.0f, 1.0f));

    // the camera has its own copy, the one in the params is gone
    CHECK(dynamic_cast<const OrthographicProjection*>(&flat.getProjection()));
    CHECK(flat.getProjection().getNear() == -2.0f);
    CHECK(flat.getProjection().getFar() == 7.0f);

    const glm::quat tilt = glm::angleAxis(0.5f, X_AXIS);
    const PerspectiveProjection projection(FOV, 0.5f, 9.0f);
    const Camera3d::Params params{
        .position = glm::vec3(1.0f, 2.0f, 3.0f),
        .rotation = tilt,
        .scale = glm::vec3(4.0f, 5.0f, 6.0f),
        .projection = projection,
    };
    const Camera3d free(params);
    CHECK(free.getPosition() == params.position);
    CHECK(free.getRotation() == tilt);
    CHECK(free.getScale() == params.scale);
    CHECK(&free.getProjection() != &projection);
    CHECK(free.getProjection().getNear() == 0.5f);
    CHECK(free.getProjection().getFar() == 9.0f);
}

TEST_CASE("a 2d camera moves, rolls and changes layers")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    Camera2d camera({ .position = glm::vec2(1.0f, 2.0f), .radians = glm::half_pi<float>(), .layer = 3.0f, .projection = OrthographicProjection(1.0f) });
    CHECK(camera.getPosition() == glm::vec3(1.0f, 2.0f, 3.0f));

    // rolled to the left, so what is above it shows up on the right
    CHECK(camera.worldToScreen(viewport, glm::vec2(1.0f, 2.5f)) == near(glm::vec2(600.0f, 200.0f), 1e-2f));

    // moving keeps the layer
    camera.setRadians(0.0f);
    camera.setPosition(glm::vec2(-1.0f, 0.5f));
    CHECK(camera.getLayer() == 3.0f);
    CHECK(camera.getView() == near(glm::translate(glm::mat4(1.0f), glm::vec3(1.0f, -0.5f, -3.0f))));

    // a layer further away makes layer 0 smaller, only in perspective
    const glm::vec2 point(-0.8f, 0.5f);
    const glm::vec2 orthographic = camera.worldToScreen(viewport, point);
    camera.setLayer(6.0f);
    CHECK(camera.worldToScreen(viewport, point) == near(orthographic, 1e-2f));
    camera.setProjection(PerspectiveProjection(FOV));
    const float far = camera.worldToScreen(viewport, point).x - 400.0f;
    camera.setLayer(3.0f);
    CHECK(camera.worldToScreen(viewport, point).x - 400.0f == near(2.0f * far, 1e-2f));
}

TEST_CASE("a 3d camera is placed and turned")
{
    // looks along +x
    const glm::quat turn = glm::angleAxis(glm::radians(-90.0f), Y_AXIS);
    const Camera3d camera({ .position = glm::vec3(1.0f, 2.0f, 3.0f), .rotation = turn, .projection = PerspectiveProjection(FOV) });
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    CHECK(camera.screenToRay(viewport, glm::vec2(400.0f, 200.0f)).direction == near(X_AXIS));
    CHECK(camera.worldToScreen(viewport, glm::vec3(5.0f, 2.0f, 3.0f)) == near(glm::vec2(400.0f, 200.0f), 1e-2f));

    // straight behind is also in the middle
    CHECK(camera.worldToScreen(viewport, glm::vec3(-5.0f, 2.0f, 3.0f)) == near(glm::vec2(400.0f, 200.0f), 1e-2f));
}

TEST_CASE_TEMPLATE("the view follows the parents of the camera", T, Camera2d, Camera3d)
{
    const glm::quat turn = glm::angleAxis(0.4f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));
    const glm::quat tilt = glm::angleAxis(-0.7f, X_AXIS);

    Node3d parent;
    T* camera = makeCamera<T>();
    parent.addChild(camera);
    parent.setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
    parent.setRotation(turn);
    camera->setPosition(glm::vec3(0.5f, 0.0f, 4.0f));
    camera->setRotation(tilt);

    // without scale the view undoes the model matrix
    CHECK(camera->getView() * camera->getModelMatrix() == near(glm::mat4(1.0f)));

    // the camera sits in the center and looks along its own -z
    const glm::vec3 ahead = turn * tilt * glm::vec3(0.0f, 0.0f, -2.0f);
    CHECK(glm::vec3(camera->getView() * glm::vec4(camera->getWorldPosition() + ahead, 1.0f)) == near(glm::vec3(0.0f, 0.0f, -2.0f)));
}

TEST_CASE_TEMPLATE("scaled and mirrored parents only move the camera", T, Camera2d, Camera3d)
{
    for (const glm::vec3& scale : { glm::vec3(0.1f), glm::vec3(-1.0f, 1.0f, 1.0f), glm::vec3(2.0f, -3.0f, 1.0f), glm::vec3(0.0f) })
    {
        CAPTURE(scale);
        Node3d parent({ .position = glm::vec3(1.0f, 2.0f, 0.0f), .scale = scale });
        T* camera = makeCamera<T>();
        camera->setPosition(glm::vec3(1.0f, 1.0f, 0.0f));
        camera->setScale(glm::vec3(5.0f));
        parent.addChild(camera);

        const glm::vec3 position = glm::vec3(1.0f, 2.0f, 0.0f) + glm::vec3(scale.x, scale.y, 0.0f);
        CHECK(camera->getView() == near(glm::translate(glm::mat4(1.0f), -position)));
    }
}

TEST_CASE_TEMPLATE("a scene only uses its own cameras", T, Camera2d, Camera3d)
{
    Scene scene;
    Scene other;
    Node3d* parent = new Node3d();
    T* camera = makeCamera<T>();

    CHECK_THROWS_AS(scene.setCamera(camera), std::invalid_argument);
    parent->addChild(camera);
    scene.addNode(parent);
    CHECK_THROWS_AS(other.setCamera(camera), std::invalid_argument);

    // adding does not pick it
    CHECK(scene.getCamera() == nullptr);
    scene.setCamera(camera);
    CHECK(scene.getCamera() == camera);

    SUBCASE("moving inside the scene keeps it in use")
    {
        camera->removeFromParent();
        CHECK(scene.getCamera() == camera);
        parent->addChild(camera);
        CHECK(scene.getCamera() == camera);
    }

    SUBCASE("removing a parent lets go of it")
    {
        scene.removeNode(parent);
        CHECK(scene.getCamera() == nullptr);
        delete parent;
    }

    SUBCASE("moving to another scene lets go of it")
    {
        other.addNode(parent);
        CHECK(scene.getCamera() == nullptr);
        CHECK(other.getCamera() == nullptr);
        CHECK_NOTHROW(other.setCamera(camera));
    }

    SUBCASE("deleting it or a parent lets go of it")
    {
        SUBCASE("camera") { delete camera; }
        SUBCASE("only known as abstract") { delete scene.getCamera(); }
        SUBCASE("parent") { delete parent; }
        CHECK(scene.getCamera() == nullptr);
    }

    SUBCASE("other cameras come and go")
    {
        T* removed = makeCamera<T>();
        scene.addNode(removed);
        scene.removeNode(removed);
        delete removed;

        T* deleted = makeCamera<T>();
        scene.addNode(deleted);
        delete deleted;
        CHECK(scene.getCamera() == camera);

        scene.setCamera(nullptr);
        CHECK(scene.getCamera() == nullptr);
        CHECK(camera->getScene() == &scene);
    }

    SUBCASE("the scene can switch between 2d and 3d")
    {
        Camera2d* flat = makeCamera<Camera2d>();
        Camera3d* free = makeCamera<Camera3d>();
        camera->addChild(flat);
        camera->addChild(free);
        scene.setCamera(flat);
        CHECK(dynamic_cast<Camera2d*>(scene.getCamera()) == flat);
        scene.setCamera(free);
        CHECK(dynamic_cast<Camera3d*>(scene.getCamera()) == free);

        // moved through the scene
        scene.getCamera()->getNode().setX(2.0f);
        CHECK(free->getX() == 2.0f);
        delete free;
        CHECK(scene.getCamera() == nullptr);
    }
}

TEST_CASE("drawing without a camera throws and leaves the state alone")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    app.scene.addNode(makeSquare(glm::vec2(0.0f), RED));
    app.scene.setCamera(nullptr);

    CHECK_NOTHROW(app.engine.update(0.016f));
    CHECK_THROWS_AS(app.scene.draw(app.engine.getViewport()), std::runtime_error);
    CHECK_THROWS_WITH(app.engine.scenePass(app.color), doctest::Contains("camera"));

    GLint framebuffer = -1;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
    CHECK(framebuffer == 0);
    CHECK(glIsEnabled(GL_BLEND) == GL_TRUE);

    app.scene.setCamera(&app.camera);
    CHECK(app.pixel(glm::vec2(0.0f)) == near(RED, 0.01f));
}

TEST_CASE("a turned camera still finds the mouse")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec2 center(400.0f, 200.0f);
    const OrthographicProjection orthographic(1.0f);
    const PerspectiveProjection perspective(FOV);

    for (const Projection* projection : { static_cast<const Projection*>(&orthographic), static_cast<const Projection*>(&perspective) })
    {
        const bool isPerspective = projection == &perspective;
        CAPTURE(isPerspective);
        Camera3d camera(*projection);
        camera.setPosition(glm::vec3(1.0f, 0.5f, 3.0f));

        // looking down by 45 degrees meets layer 0 three units lower
        camera.setRotation(glm::angleAxis(glm::radians(-45.0f), X_AXIS));
        CHECK(camera.screenToWorld(viewport, center) == near(glm::vec2(1.0f, -2.5f)));

        // orthographic rays start 1000 units away, which costs some precision
        for (const glm::vec2& screen : { glm::vec2(0.0f), glm::vec2(123.0f, 45.0f), glm::vec2(800.0f, 400.0f) })
        {
            CHECK(camera.worldToScreen(viewport, camera.screenToWorld(viewport, screen)) == near(screen, 5e-2f));
        }

        // a roll turns the image the other way
        camera.setRotation(glm::angleAxis(glm::radians(90.0f), Z_AXIS));
        CHECK(camera.screenToRay(viewport, center).direction == near(glm::vec3(0.0f, 0.0f, -1.0f)));
        CHECK(camera.worldToScreen(viewport, glm::vec2(1.0f, 0.7f)).x > center.x);

        // along layer 0 nothing is under the mouse, on it or above it
        for (float z : { 0.0f, 3.0f })
        {
            camera.setZ(z);
            for (const glm::vec3& axis : { X_AXIS, Y_AXIS })
            {
                camera.setRotation(glm::angleAxis(glm::radians(90.0f), axis));
                CHECK(isInfinite(camera.screenToWorld(viewport, center)));
            }
        }

        // facing away, only orthographic has no behind
        camera.setRotation(glm::angleAxis(glm::radians(180.0f), Y_AXIS));
        CHECK(isInfinite(camera.screenToWorld(viewport, center)) == isPerspective);
    }
}

TEST_CASE("a camera on a moving node is drawn and keeps the mouse in place")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    Node2d* player = new Node2d({ .scale = glm::vec2(-0.5f, 0.5f) });
    app.scene.addNode(player);
    player->addChild(&app.camera);
    CHECK(app.scene.getCamera() == &app.camera);

    // one square in the world and one fixed to the camera
    app.scene.addNode(makeSquare(glm::vec2(3.0f, 1.0f), RED));
    app.camera.addChild(makeSquare(glm::vec2(1.0f, 0.5f), GREEN));
    Button* button = new Button({ .position = glm::vec2(3.0f, 1.0f), .surface = std::make_shared<BoxSurface>(glm::vec3(0.2f, 0.2f, 0.0f)) });
    app.scene.addNode(button);

    player->setPosition(glm::vec2(3.0f, 1.0f));
    app.step();
    const glm::ivec2 center(100, 50);
    const glm::ivec2 hud = center + glm::ivec2(-50, -25);
    CHECK(app.engine.readScreen().at(center.x, center.y) == near(RED, 0.01f));
    CHECK(app.engine.readScreen().at(hud.x, hud.y) == near(GREEN, 0.01f));
    app.mouse.moveTo(glm::vec2(3.0f, 1.0f));
    CHECK(app.engine.getMouse().getPosition() == near(glm::vec2(center), 0.01f));
    CHECK(button->getIsHovered());

    // the world stays behind, the child comes along
    player->setPosition(glm::vec2(2.5f, 1.0f));
    app.step();
    CHECK(app.engine.readScreen().at(center.x, center.y) != near(RED, 0.01f));
    CHECK(app.engine.readScreen().at(center.x + 50, center.y) == near(RED, 0.01f));
    CHECK(app.engine.readScreen().at(hud.x, hud.y) == near(GREEN, 0.01f));
    CHECK(!button->getIsHovered());

    // a quarter turn to the left moves what was on the right to the bottom
    player->setPosition(glm::vec2(2.75f, 1.0f));
    player->setRadians(glm::half_pi<float>());
    app.step();
    CHECK(app.engine.readScreen().at(center.x, center.y + 25) == near(RED, 0.01f));
}
