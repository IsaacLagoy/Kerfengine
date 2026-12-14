#include "Harness.h"

#include <glm/gtc/matrix_transform.hpp>

#include <initializer_list>
#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

namespace {

const glm::vec4 RED(1.0f, 0.0f, 0.0f, 1.0f);
const glm::vec4 GREEN(0.0f, 1.0f, 0.0f, 1.0f);
const float FOV = glm::radians(60.0f);

// spans +-size around its position
Model2d* makeSquare(const glm::vec2& position, float size, float layer, const glm::vec4& color)
{
    return new Model2d({
        .position = position,
        .scale = glm::vec2(size),
        .layer = layer,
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

TEST_CASE("perspective rejects values that cannot be drawn")
{
    // degrees, and an orthographic clip range
    CHECK_THROWS_AS(PerspectiveProjection(60.0f), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(0.0f), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(FOV, -1000.0f, 1000.0f), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(FOV, 10.0f, 1.0f), std::invalid_argument);

    const PerspectiveProjection projection(FOV, 0.5f, 20.0f);
    CHECK(projection.getNear() == 0.5f);
    CHECK(projection.getFar() == 20.0f);
    CHECK_THROWS_AS(projection.getMatrix(Viewport()), std::runtime_error);
}

TEST_CASE("the fov covers the side the viewport keeps")
{
    const PerspectiveProjection projection(FOV, 0.5f, 20.0f);
    const glm::ivec2 size(800, 400);

    // glm takes the vertical fov
    CHECK(projection.getMatrix(Viewport(size, Viewport::KeepDim::Height)) == near(glm::perspective(FOV, 2.0f, 0.5f, 20.0f), 1e-5f));

    const float vertical = 2.0f * glm::atan(glm::tan(FOV * 0.5f) / 2.0f);
    CHECK(projection.getMatrix(Viewport(size, Viewport::KeepDim::Width)) == near(glm::perspective(vertical, 2.0f, 0.5f, 20.0f), 1e-5f));
}

TEST_CASE("perspective frames layer 0 like orthographic")
{
    const glm::vec2 world(0.4f, -0.3f);
    for (Viewport::KeepDim keepDim : { Viewport::KeepDim::Width, Viewport::KeepDim::Height })
    {
        for (const glm::ivec2& size : { glm::ivec2(800, 400), glm::ivec2(400, 800), glm::ivec2(500, 500) })
        {
            for (float zoom : { 0.15f, 1.0f, 2.5f })
            {
                const Viewport viewport(size, keepDim);
                const PerspectiveProjection projection(FOV);
                const Camera3d orthographic(OrthographicProjection{zoom});
                Camera3d perspective(projection);
                perspective.setZ(projection.getFramingZ(zoom));

                CAPTURE(size);
                CAPTURE(zoom);
                CHECK(perspective.worldToScreen(viewport, world) == near(orthographic.worldToScreen(viewport, world), 1e-2f));
                CHECK(perspective.getWindowCorners(viewport).at("topRight") == near(orthographic.getWindowCorners(viewport).at("topRight"), 1e-4f / zoom));
            }
        }
    }

    // new cameras already see layer 0, orthographic ones stay at 0
    CHECK(Camera3d(PerspectiveProjection{FOV}).getPosition() == near(glm::vec3(0.0f, 0.0f, 1.0f / glm::tan(FOV * 0.5f))));
    CHECK(Camera3d(OrthographicProjection{0.5f}).getPosition() == glm::vec3(0.0f));
}

TEST_CASE("moving and switching keep the rest of the camera")
{
    Camera2d camera(OrthographicProjection{1.0f});
    camera.setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
    camera.setPosition(glm::vec2(4.0f, 5.0f));
    CHECK(camera.getPosition() == glm::vec3(4.0f, 5.0f, 3.0f));
    camera.setZ(6.0f);
    CHECK(camera.getPosition() == glm::vec3(4.0f, 5.0f, 6.0f));
    CHECK(camera.getView() == near(glm::translate(glm::mat4(1.0f), glm::vec3(-4.0f, -5.0f, -6.0f))));

    camera.setProjection(PerspectiveProjection{FOV});
    CHECK(dynamic_cast<const PerspectiveProjection*>(&camera.getProjection()));
    CHECK(camera.getPosition() == glm::vec3(4.0f, 5.0f, 6.0f));
}

TEST_CASE("every camera has its own projection")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::mat4 perspective = PerspectiveProjection{FOV}.getMatrix(viewport);
    const glm::mat4 orthographic = OrthographicProjection{2.0f}.getMatrix(viewport);

    // changing one camera leaves another with the same projection alone
    Camera3d camera(PerspectiveProjection{FOV});
    Camera3d other(camera.getProjection());
    CHECK(other.getProjection().getMatrix(viewport) == perspective);
    other.setProjection(OrthographicProjection{2.0f});
    CHECK(other.getProjection().getMatrix(viewport) == orthographic);
    CHECK(camera.getProjection().getMatrix(viewport) == perspective);

    // a camera can be given its own projection
    camera.setProjection(camera.getProjection());
    CHECK(camera.getProjection().getMatrix(viewport) == perspective);
}

TEST_CASE("rays pass through what is under the pixel")
{
    // an image with bars above and below
    Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    viewport.setScreenRect(glm::vec4(0.0f, 100.0f, 800.0f, 400.0f));

    // a distant far plane must not cost precision
    const OrthographicProjection orthographic(0.5f);
    const PerspectiveProjection perspective(FOV);
    const PerspectiveProjection distant(FOV, 0.01f, 1e7f);
    int index = 0;
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective, &distant })
    {
        Camera3d camera(*projection);
        camera.setPosition(glm::vec3(1.0f, -0.5f, 4.0f));
        ++index;
        CAPTURE(index);

        for (const glm::vec3& point : { glm::vec3(0.3f, 0.2f, 0.0f), glm::vec3(1.5f, -1.0f, 2.0f), glm::vec3(-2.0f, 1.0f, -5.0f) })
        {
            const Ray ray = camera.screenToRay(viewport, camera.worldToScreen(viewport, point));
            const float distance = glm::dot(point - ray.origin, ray.direction);
            CHECK(glm::length(ray.direction) == near(1.0f));
            CHECK(ray.direction.z < 0.0f);
            CHECK(distance > 0.0f);
            CHECK(ray.origin + ray.direction * distance == near(point, 1e-3f));
        }

        for (const glm::vec2& screen : { glm::vec2(0.0f, 100.0f), glm::vec2(123.0f, 456.0f), glm::vec2(800.0f, 500.0f) })
        {
            CHECK(camera.worldToScreen(viewport, camera.screenToWorld(viewport, screen)) == near(screen, 1e-2f));
        }
    }
}

TEST_CASE("only perspective has a behind")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec2 screen(600.0f, 100.0f);

    Camera3d perspective(PerspectiveProjection{FOV});
    for (float z : { 0.0f, -3.0f })
    {
        perspective.setZ(z);
        CHECK(isInfinite(perspective.screenToWorld(viewport, screen)));
        CHECK(isInfinite(perspective.worldToScreen(viewport, glm::vec2(0.1f, 0.2f))));
        CHECK(isInfinite(perspective.getWindowCorners(viewport).at("topLeft")));
        CHECK(!isInfinite(perspective.worldToScreen(viewport, glm::vec3(0.1f, 0.2f, z - 1.0f))));
    }

    // layer 0 is outside of this clip range, but the mouse still lines up with every layer
    Camera3d orthographic(OrthographicProjection{1.0f, 1.0f, 10.0f});
    for (float z : { 0.0f, -3.0f, 50.0f })
    {
        orthographic.setZ(z);
        CHECK(orthographic.screenToWorld(viewport, screen) == near(glm::vec2(0.5f, 0.25f)));
        CHECK(orthographic.worldToScreen(viewport, glm::vec3(0.5f, 0.25f, 7.0f)) == near(screen, 1e-3f));
    }
}

TEST_CASE("perspective is drawn")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    const PerspectiveProjection projection(FOV);

    // a child on layer 0 covers its parent
    Model2d* parent = makeSquare(glm::vec2(0.1f, 0.0f), 0.3f, 0.0f, RED);
    parent->addChild(makeSquare(glm::vec2(0.2f, 0.1f), 0.5f, 0.0f, GREEN));
    app.scene.addNode(parent);

    // flat scenes look the same through both projections
    const Image orthographic = app.grab();
    app.camera.setProjection(projection);
    app.camera.setZ(projection.getFramingZ(1.0f));
    const Image perspective = app.grab();
    CHECK(compareImages(perspective, orthographic).matches);

    // the same size at half and twice the distance
    app.scene.removeNode(parent);
    delete parent;
    const float distance = projection.getFramingZ(1.0f);
    app.scene.addNode(makeSquare(glm::vec2(-0.2f, 0.0f), 0.1f, distance * 0.5f, RED));
    app.scene.addNode(makeSquare(glm::vec2(1.0f, 0.0f), 0.1f, -distance, GREEN));

    // pixel reads where layer 0 would be
    CHECK(app.pixel(glm::vec2(-0.4f, 0.0f)) == near(RED, 0.01f));
    CHECK(app.pixel(glm::vec2(-0.57f, 0.0f)) == near(RED, 0.01f));
    CHECK(app.pixel(glm::vec2(-0.63f, 0.0f)) != near(RED, 0.01f));
    CHECK(app.pixel(glm::vec2(0.5f, 0.0f)) == near(GREEN, 0.01f));
    CHECK(app.pixel(glm::vec2(0.53f, 0.0f)) == near(GREEN, 0.01f));
    CHECK(app.pixel(glm::vec2(0.57f, 0.0f)) != near(GREEN, 0.01f));
}

TEST_CASE("the mouse works on layer 0 in perspective")
{
    TestApp app({ .size = glm::ivec2(400, 200) });
    app.camera.setProjection(PerspectiveProjection{FOV});
    app.camera.setPosition(glm::vec3(2.0f, 1.0f, 5.0f));

    Drag* drag = new Drag({ .position = glm::vec2(3.0f, 1.5f), .collider = Collider2D::box(0.2f, 0.2f) });
    app.scene.addNode(drag);

    app.mouse.moveTo(glm::vec2(3.12f, 1.5f));
    CHECK(!drag->getIsHovered());
    app.mouse.moveTo(glm::vec2(3.08f, 1.5f));
    CHECK(drag->getIsHovered());

    app.mouse.drag(glm::vec2(3.0f, 1.5f), glm::vec2(1.0f, 0.5f));
    CHECK(glm::vec2(drag->getWorldPosition()) == near(glm::vec2(1.0f, 0.5f), 1e-3f));

    // the drag is let go where it was when the camera moves past it
    app.mouse.press();
    CHECK(drag->getIsDown());
    const glm::vec3 position = drag->getWorldPosition();
    app.camera.setZ(-1.0f);
    app.step(2);
    CHECK(!drag->getIsHovered());
    CHECK(!drag->getIsDown());
    CHECK(drag->getWorldPosition() == position);
}
