#include "Harness.h"

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a viewport maps the window to the image")
{
    const Viewport full(glm::ivec2(800, 400), Viewport::KeepDim::Height);
    CHECK(full.getSize() == glm::ivec2(800, 400));
    CHECK(full.getAspect() == doctest::Approx(2.0f));
    CHECK(full.getKeepDim() == Viewport::KeepDim::Height);
    CHECK(full.getScreenRect() == glm::vec4(0.0f, 0.0f, 800.0f, 400.0f));

    // the image is centered with bars above and below, y points up
    Viewport viewport = full;
    viewport.setScreenRect(glm::vec4(0.0f, 100.0f, 800.0f, 400.0f));
    CHECK(viewport.screenToNdc(glm::vec2(0.0f, 100.0f)) == near(glm::vec2(-1.0f, 1.0f)));
    CHECK(viewport.screenToNdc(glm::vec2(800.0f, 500.0f)) == near(glm::vec2(1.0f, -1.0f)));
    CHECK(viewport.screenToNdc(glm::vec2(400.0f, 0.0f)) == near(glm::vec2(0.0f, 1.5f)));
    CHECK(viewport.ndcToScreen(glm::vec2(0.5f, 0.5f)) == near(glm::vec2(600.0f, 200.0f)));

    // a minimized window has no pixels
    const Viewport empty(glm::ivec2(0), Viewport::KeepDim::Width);
    CHECK(empty.getAspect() == 1.0f);
    CHECK(empty.screenToNdc(glm::vec2(0.0f)) == near(glm::vec2(-1.0f, 1.0f)));
}

TEST_CASE("a viewport needs a side to keep")
{
    Viewport viewport;
    CHECK(viewport.getKeepDim() == Viewport::KeepDim::Invalid);

    const Camera2d camera(OrthographicProjection{1.0f});
    CHECK_THROWS_AS(camera.getProjection().getMatrix(viewport), std::runtime_error);
    CHECK_THROWS_AS(camera.screenToWorld(viewport, glm::vec2(0.0f)), std::runtime_error);

    viewport.setSize(glm::ivec2(200, 100), Viewport::KeepDim::Width);
    CHECK_NOTHROW(camera.getProjection().getMatrix(viewport));
}

TEST_CASE("one camera works with several viewports")
{
    Camera2d camera(OrthographicProjection{1.0f});
    camera.setPosition(glm::vec2(2.0f, 0.0f));

    // a minimap in the top right corner of the main view
    const Viewport main(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    Viewport minimap(glm::ivec2(100, 100), Viewport::KeepDim::Width);
    minimap.setScreenRect(glm::vec4(700.0f, 0.0f, 100.0f, 100.0f));

    CHECK(camera.worldToScreen(main, glm::vec2(2.0f, 0.0f)) == near(glm::vec2(400.0f, 200.0f), 1e-3f));
    CHECK(camera.worldToScreen(minimap, glm::vec2(2.0f, 0.0f)) == near(glm::vec2(750.0f, 50.0f), 1e-3f));
    CHECK(camera.screenToWorld(main, glm::vec2(800.0f, 0.0f)) == near(glm::vec2(3.0f, 0.5f)));
    CHECK(camera.screenToWorld(minimap, glm::vec2(800.0f, 0.0f)) == near(glm::vec2(3.0f, 1.0f)));
}

TEST_CASE("the engine tells its viewport what was drawn")
{
    // the default passes cover the window
    TestApp app({ .size = glm::ivec2(400, 200) });
    CHECK(app.engine.getViewport().getSize() == glm::ivec2(400, 200));
    CHECK(app.engine.getViewport().getKeepDim() == Viewport::KeepDim::Width);
    CHECK(app.engine.getViewport().getScreenRect() == glm::vec4(0.0f, 0.0f, 400.0f, 200.0f));

    const Target square(TargetSize::fromPixels(64, 64), Format::RGBA8, Filter::Nearest, "uColor");
    const Target tall(TargetSize::fitHeight(50), Format::RGBA8, Filter::Nearest, "uColor");

    app.engine.scenePass(square);
    app.engine.present(square, PresentFit::Pillarbox);
    CHECK(app.engine.getViewport().getSize() == glm::ivec2(64, 64));
    CHECK(app.engine.getViewport().getKeepDim() == Viewport::KeepDim::Width);
    CHECK(app.engine.getViewport().getScreenRect() == glm::vec4(100.0f, 0.0f, 200.0f, 200.0f));

    // the last scene pass of a frame wins
    app.engine.scenePass(square);
    app.engine.scenePass(tall);
    app.engine.present(tall);
    CHECK(app.engine.getViewport().getSize() == glm::ivec2(100, 50));
    CHECK(app.engine.getViewport().getKeepDim() == Viewport::KeepDim::Height);
    CHECK(app.engine.getViewport().getScreenRect() == glm::vec4(0.0f, 0.0f, 400.0f, 200.0f));
}

TEST_CASE("a camera is ready as soon as the scene switches to it")
{
    // bars on the sides, so the mouse is wrong without the viewport
    TestApp app({ .size = glm::ivec2(400, 200) });
    const Target square(TargetSize::fromPixels(64, 64), Format::RGBA8, Filter::Nearest, "uColor");
    app.onRender = [&] {
        app.engine.scenePass(square);
        app.engine.present(square, PresentFit::Pillarbox);
    };

    Button* button = new Button({ .position = glm::vec2(5.9f, 0.9f), .surface = std::make_shared<BoxSurface>(glm::vec3(0.2f, 0.2f, 0.0f)) });
    app.scene.addNode(button);
    Camera2d* second = new Camera2d(OrthographicProjection(1.0f));
    second->setPosition(glm::vec2(5.0f, 0.0f));
    app.scene.addNode(second);
    app.step();

    // the second camera sees the button where the first sees nothing
    app.mouse.moveTo(glm::vec2(0.9f, 0.9f));
    CHECK(!button->getIsHovered());

    app.scene.setCamera(second);
    app.engine.update(0.016f);
    CHECK(button->getIsHovered());
}
