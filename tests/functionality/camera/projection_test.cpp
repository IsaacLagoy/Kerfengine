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

template <glm::length_t L>
bool isInfinite(const glm::vec<L, float>& point)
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

TEST_CASE("the screen reaches any distance in front of the camera")
{
    // an image with bars above and below
    Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    viewport.setScreenRect(glm::vec4(0.0f, 100.0f, 800.0f, 400.0f));

    const glm::vec3 position(1.0f, -0.5f, 4.0f);
    const glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));
    const glm::quat sideways = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    const OrthographicProjection orthographic(0.5f);
    const PerspectiveProjection perspective(FOV);
    const PerspectiveProjection distant(FOV, 0.01f, 1e7f);
    int index = 0;
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective, &distant })
    {
        ++index;
        CAPTURE(index);

        for (const glm::quat& rotation : { glm::quat(1.0f, 0.0f, 0.0f, 0.0f), tilt, sideways })
        {
            const Camera3d camera({ .position = position, .rotation = rotation, .projection = *projection });
            const glm::vec3 forward = rotation * glm::vec3(0.0f, 0.0f, -1.0f);

            for (float distance : { 0.5f, 3.0f, 200.0f })
            {
                CAPTURE(distance);
                const float tolerance = 1e-4f * glm::max(distance, 10.0f);

                // straight ahead in the middle of the image
                CHECK(camera.screenToWorld3d(viewport, glm::vec2(400.0f, 300.0f), distance) == near(position + forward * distance, tolerance));

                for (const glm::vec2& screen : { glm::vec2(0.0f, 100.0f), glm::vec2(123.0f, 456.0f), glm::vec2(800.0f, 500.0f) })
                {
                    const glm::vec3 point = camera.screenToWorld3d(viewport, screen, distance);
                    CHECK(glm::dot(point - position, forward) == near(distance, tolerance));
                    CHECK(camera.worldToScreen(viewport, point) == near(screen, 5e-2f));

                    // the ray of the same pixel goes through it
                    const Ray ray = camera.screenToRay(viewport, screen);
                    CHECK(ray.origin + ray.direction * glm::dot(point - ray.origin, ray.direction) == near(point, tolerance));
                }
            }
        }

        // agrees with the z = 0 plane when it is straight ahead
        const Camera3d straight({ .position = position, .projection = *projection });
        const glm::vec2 screen(123.0f, 456.0f);
        CHECK(glm::vec2(straight.screenToWorld3d(viewport, screen, position.z)) == near(straight.screenToWorld(viewport, screen), 1e-3f));
    }
}

TEST_CASE("the window corners at a distance in front of the camera")
{
    // an image with bars above and below, so the corners are not the window's
    Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    viewport.setScreenRect(glm::vec4(0.0f, 100.0f, 800.0f, 400.0f));
    const std::map<std::string, glm::vec2> screens = {
        { "topLeft", glm::vec2(0.0f, 100.0f) },
        { "topRight", glm::vec2(800.0f, 100.0f) },
        { "bottomLeft", glm::vec2(0.0f, 500.0f) },
        { "bottomRight", glm::vec2(800.0f, 500.0f) },
    };

    const glm::vec3 position(1.0f, -0.5f, 4.0f);
    const glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));
    const glm::vec3 forward = tilt * glm::vec3(0.0f, 0.0f, -1.0f);
    const OrthographicProjection orthographic(0.5f);
    const PerspectiveProjection perspective(FOV);
    int index = 0;
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective })
    {
        ++index;
        CAPTURE(index);

        const Camera3d camera({ .position = position, .rotation = tilt, .projection = *projection });
        for (float distance : { 0.5f, 3.0f, 200.0f })
        {
            CAPTURE(distance);
            const float tolerance = 1e-4f * glm::max(distance, 10.0f);
            const std::map<std::string, glm::vec3> corners = camera.getWindowCorners3d(viewport, distance);
            REQUIRE(corners.size() == screens.size());
            for (const auto& [key, screen] : screens)
            {
                CAPTURE(key);
                const glm::vec3 corner = corners.at(key);
                CHECK(corner == near(camera.screenToWorld3d(viewport, screen, distance), tolerance));
                CHECK(glm::dot(corner - position, forward) == near(distance, tolerance));
                CHECK(camera.worldToScreen(viewport, corner) == near(screen, 5e-2f));
            }
        }

        // agrees with the z = 0 plane when it is straight ahead
        const Camera3d straight({ .position = position, .projection = *projection });
        const std::map<std::string, glm::vec2> flat = straight.getWindowCorners(viewport);
        for (const auto& [key, corner] : straight.getWindowCorners3d(viewport, position.z))
        {
            CAPTURE(key);
            CHECK(glm::vec2(corner) == near(flat.at(key), 1e-3f));
        }
    }

    // a perspective camera sees nothing level with or behind it
    const Camera3d camera({ .position = position, .rotation = tilt, .projection = perspective });
    for (float distance : { 0.0f, -2.0f })
    {
        for (const auto& [key, corner] : camera.getWindowCorners3d(viewport, distance))
        {
            CAPTURE(key);
            CHECK(isInfinite(corner));
        }
    }
}

TEST_CASE("the mouse gives a ray")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec2 screen(600.0f, 100.0f);
    Mouse mouse(nullptr);
    mouse.setSimulatedWindowSize(viewport.getSize());
    mouse.simulate({ .position = screen });
    mouse.update();
    CHECK(mouse.getScreenPosition() == near(screen));

    const OrthographicProjection orthographic(0.5f);
    const PerspectiveProjection perspective(FOV);
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective })
    {
        const glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));
        const Camera3d camera({ .position = glm::vec3(1.0f, -0.5f, 4.0f), .rotation = tilt, .projection = *projection });

        const Ray ray = mouse.mouseRay(camera, viewport);
        const glm::vec3 point = camera.screenToWorld3d(viewport, screen, 3.0f);
        const float distance = glm::dot(point - ray.origin, ray.direction);
        CHECK(distance > 0.0f);
        CHECK(ray.origin + ray.direction * distance == near(point, 1e-3f));
    }
}

TEST_CASE("the mouse reaches any distance in front of the camera")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec2 screen(600.0f, 100.0f);
    Mouse mouse(nullptr);
    mouse.setSimulatedWindowSize(viewport.getSize());
    mouse.simulate({ .position = screen });
    mouse.update();

    const glm::vec3 position(1.0f, -0.5f, 4.0f);
    const glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));
    const Camera3d orthographic({ .position = position, .rotation = tilt, .projection = OrthographicProjection(0.5f) });
    const Camera3d perspective({ .position = position, .rotation = tilt, .projection = PerspectiveProjection(FOV) });
    for (const Camera3d* camera : { &orthographic, &perspective })
    {
        for (float distance : { 0.5f, 3.0f, 200.0f })
        {
            CAPTURE(distance);
            const glm::vec3 point = mouse.mouseWorld(*camera, viewport, distance);
            CHECK(point == camera->screenToWorld3d(viewport, screen, distance));
            CHECK(camera->worldToScreen(viewport, point) == near(screen, 5e-2f));
        }
    }
    CHECK(isInfinite(mouse.mouseWorld(perspective, viewport, -2.0f)));
}

TEST_CASE("the mouse is nowhere while the window has no size")
{
    TestApp app({ .size = glm::ivec2(400, 200) });
    Drag* drag = new Drag({ .surface = std::make_shared<BoxSurface>(glm::vec3(0.2f, 0.2f, 0.0f)) });
    app.scene.addNode(drag);
    app.mouse.moveTo(glm::vec2(0.0f));
    CHECK(drag->getIsHovered());

    Mouse& mouse = app.engine.getMouse();
    for (const glm::ivec2& size : { glm::ivec2(0), glm::ivec2(400, 0), glm::ivec2(0, 200) })
    {
        CAPTURE(size);
        mouse.setSimulatedWindowSize(size);
        app.step();
        CHECK(isInfinite(mouse.mouseWorld(app.camera, app.engine.getViewport())));
        CHECK(isInfinite(mouse.mouseWorld(app.camera, app.engine.getViewport(), 1.0f)));
        CHECK(!drag->getIsHovered());
    }

    // back where it was once the window has a size again
    mouse.setSimulatedWindowSize(glm::ivec2(400, 200));
    app.step();
    CHECK(drag->getIsHovered());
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
        CHECK(isInfinite(perspective.worldToScreen(viewport, glm::vec3(0.1f, 0.2f, z))));
        CHECK(isInfinite(perspective.getWindowCorners(viewport).at("topLeft")));
        CHECK(!isInfinite(perspective.worldToScreen(viewport, glm::vec3(0.1f, 0.2f, z - 1.0f))));
    }
    for (float distance : { 0.0f, -2.0f })
    {
        CHECK(isInfinite(perspective.screenToWorld3d(viewport, screen, distance)));
    }

    // layer 0 is outside of this clip range, but the mouse still lines up with every layer
    Camera3d orthographic(OrthographicProjection{1.0f, 1.0f, 10.0f});
    for (float z : { 0.0f, -3.0f, 50.0f })
    {
        orthographic.setZ(z);
        CHECK(orthographic.screenToWorld(viewport, screen) == near(glm::vec2(0.5f, 0.25f)));
        CHECK(orthographic.worldToScreen(viewport, glm::vec3(0.5f, 0.25f, 7.0f)) == near(screen, 1e-3f));
        CHECK(orthographic.screenToWorld3d(viewport, screen, -2.0f) == near(glm::vec3(0.5f, 0.25f, z + 2.0f)));
    }
}

TEST_CASE("points behind the camera have a place on the screen")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec3 position(1.0f, -0.5f, 4.0f);
    const glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 0.5f)));

    for (const glm::quat& rotation : { glm::quat(1.0f, 0.0f, 0.0f, 0.0f), tilt })
    {
        const Camera3d orthographic({ .position = position, .rotation = rotation, .projection = OrthographicProjection(0.5f) });
        const Camera3d perspective({ .position = position, .rotation = rotation, .projection = PerspectiveProjection(FOV) });

        for (const glm::vec3& offset : { glm::vec3(0.0f, 0.0f, 2.0f), glm::vec3(0.4f, -0.3f, 0.5f), glm::vec3(-3.0f, 1.0f, 20.0f) })
        {
            const glm::vec3 behind = position + rotation * offset;

            // the distance does not matter to orthographic
            const glm::vec3 ahead = position + rotation * glm::vec3(offset.x, offset.y, -offset.z);
            CHECK(orthographic.worldToScreen(viewport, behind) == near(orthographic.worldToScreen(viewport, ahead), 1e-2f));

            // the line through a perspective camera comes out on the opposite side
            CHECK(perspective.worldToScreen(viewport, behind) == near(perspective.worldToScreen(viewport, position - rotation * offset), 1e-2f));
            CHECK(perspective.worldToScreen(viewport, behind) == near(glm::vec2(800.0f, 400.0f) - perspective.worldToScreen(viewport, ahead), 1e-2f));
        }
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

    Drag* drag = new Drag({ .position = glm::vec2(3.0f, 1.5f), .surface = std::make_shared<BoxSurface>(glm::vec3(0.2f, 0.2f, 0.0f)) });
    app.scene.addNode(drag);

    app.mouse.moveTo(glm::vec2(3.12f, 1.5f));
    CHECK(!drag->getIsHovered());
    app.mouse.moveTo(glm::vec2(3.08f, 1.5f));
    CHECK(drag->getIsHovered());

    app.mouse.drag(glm::vec2(3.0f, 1.5f), glm::vec2(1.0f, 0.5f));
    CHECK(glm::vec2(drag->getWorldPosition()) == near(glm::vec2(1.0f, 0.5f), 1e-3f));

    // the drag stays in hand but waits where it was while the camera is past it
    app.mouse.moveTo(glm::vec2(1.0f, 0.5f));
    app.mouse.press();
    CHECK(drag->getIsDown());
    const glm::vec3 position = drag->getWorldPosition();
    app.camera.setZ(-1.0f);
    app.step(2);
    CHECK(!drag->getIsHovered());
    CHECK(drag->getIsDown());
    CHECK(app.scene.getSelectedDrag() == drag);
    CHECK(drag->getWorldPosition() == position);

    // and follows again without a jump once the camera is back
    app.camera.setZ(5.0f);
    app.step();
    CHECK(drag->getWorldPosition() == near(position, 1e-3f));
    app.mouse.moveTo(glm::vec2(2.0f, 1.0f));
    CHECK(glm::vec2(drag->getWorldPosition()) == near(glm::vec2(2.0f, 1.0f), 1e-3f));
    app.mouse.release();
    CHECK(!drag->getIsDown());
}
