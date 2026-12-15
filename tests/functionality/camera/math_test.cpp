#include "Harness.h"

#include <glm/gtc/matrix_transform.hpp>

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

// the view is 2 / zoom wide and its height follows the viewport
TEST_CASE("the view follows zoom and viewport")
{
    for (float zoom : { 0.15f, 1.0f, 2.5f })
    {
        for (const glm::ivec2& size : { glm::ivec2(300, 600), glm::ivec2(500, 500), glm::ivec2(1600, 900) })
        {
            Camera2d camera(OrthographicProjection{zoom});
            const Viewport viewport(size, Viewport::KeepDim::Width);
            const float w = 1.0f / zoom;
            const float h = w / (static_cast<float>(size.x) / static_cast<float>(size.y));
            CHECK(camera.getProjection().getMatrix(viewport) == near(glm::ortho(-w, w, -h, h, -1000.0f, 1000.0f), 1e-5f));
            CHECK(camera.getView() == glm::mat4(1.0f));

            camera.setPosition(glm::vec2(3.0f, -2.0f));
            CHECK(camera.getView() == near(glm::translate(glm::mat4(1.0f), glm::vec3(-3.0f, 2.0f, 0.0f)), 1e-5f));
        }
    }

    const OrthographicProjection projection(2.0f, -5.0f, 10.0f);
    const glm::ivec2 size(1000, 500);
    CHECK(projection.getNear() == -5.0f);
    CHECK(projection.getFar() == 10.0f);
    CHECK(projection.getMatrix(Viewport(size, Viewport::KeepDim::Width)) == near(glm::ortho(-0.5f, 0.5f, -0.25f, 0.25f, -5.0f, 10.0f), 1e-5f));

    // the same size with the height kept instead
    CHECK(projection.getMatrix(Viewport(size, Viewport::KeepDim::Height)) == near(glm::ortho(-1.0f, 1.0f, -0.5f, 0.5f, -5.0f, 10.0f), 1e-5f));
}

TEST_CASE("a scene updates without a camera but cannot be drawn")
{
    Scene scene;
    scene.addNode(new Button(glm::vec2(0.0f), 0.0f, glm::vec2(1.0f), nullptr, nullptr, nullptr, std::make_shared<BoxSurface>(glm::vec3(1.0f, 1.0f, 0.0f))));
    Mouse mouse(nullptr);
    scene.update(0.016f, mouse, Viewport());
    CHECK(scene.getCamera() == nullptr);
    CHECK_THROWS_AS(scene.draw(Viewport(glm::ivec2(800, 600), Viewport::KeepDim::Width)), std::runtime_error);
}

TEST_CASE("mouse picking")
{
    Camera2d camera(OrthographicProjection{0.5f});

    // an 800x400 image centered in an 800x600 window
    Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    viewport.setScreenRect(glm::vec4(0.0f, 100.0f, 800.0f, 400.0f));
    CHECK(camera.screenToWorld(viewport, glm::vec2(400.0f, 300.0f)) == near(glm::vec2(0.0f)));
    CHECK(camera.screenToWorld(viewport, glm::vec2(0.0f, 100.0f)) == near(glm::vec2(-2.0f, 1.0f)));
    CHECK(camera.getWindowCorners(viewport).at("bottomRight") == near(glm::vec2(2.0f, -1.0f)));

    camera.setPosition(glm::vec2(1.0f, -0.5f));
    CHECK(camera.screenToWorld(viewport, glm::vec2(400.0f, 300.0f)) == near(glm::vec2(1.0f, -0.5f)));

    // round trips with a moved camera
    for (const glm::vec2& screen : { glm::vec2(0.0f, 100.0f), glm::vec2(123.0f, 456.0f), glm::vec2(800.0f, 500.0f) })
    {
        CHECK(camera.worldToScreen(viewport, camera.screenToWorld(viewport, screen)) == near(screen, 1e-2f));
    }

    // buttons and drags are hit the same on every layer, also through a parent
    for (float layer : { -20.0f, 0.0f, 3.5f, 100.0f })
    {
        Scene scene;
        Node2d* parent = new Node2d(glm::vec2(0.5f, 0.0f), 0.3f, glm::vec2(2.0f));
        parent->setLayer(layer);
        Drag* drag = new Drag(glm::vec2(0.2f, 0.1f), 0.0f, glm::vec2(0.25f), nullptr, nullptr, nullptr, std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)));
        drag->setLayer(0.5f);
        parent->addChild(drag);
        scene.addNode(parent);

        const glm::vec2 center(drag->getWorldPosition());
        const auto mouse = [&](const glm::vec2& offset) {
            return camera.screenToRay(viewport, camera.worldToScreen(viewport, center + offset));
        };
        drag->updateButton(0.016f, mouse(glm::vec2(2.0f)), false, false, false);
        CHECK(!drag->getIsHovered());

        // pick up, then move
        drag->updateButton(0.016f, mouse(glm::vec2(0.1f, 0.0f)), true, true, false);
        CHECK(drag->getIsHovered());
        CHECK(scene.getSelectedDrag() == drag);
        drag->updateButton(0.016f, mouse(glm::vec2(0.4f, 0.2f)), false, true, false);
        CHECK(glm::vec2(drag->getWorldPosition()) == near(center + glm::vec2(0.3f, 0.2f)));
        CHECK(drag->getLayer() == 0.5f);
    }
}
