#include <kerf/kerf.h>

#include <glm/gtc/matrix_transform.hpp>

#include <cstdlib>
#include <iostream>

using namespace kerf;

#define CHECK(cond)                                                                 \
    do                                                                              \
    {                                                                               \
        if (!(cond))                                                                \
        {                                                                           \
            std::cerr << "CHECK failed: " #cond " (" << __FILE__ << ":" << __LINE__ \
                      << ")" << std::endl;                                          \
            std::abort();                                                           \
        }                                                                           \
    } while (0)

namespace {

bool isNear(const glm::vec2& a, const glm::vec2& b, float tolerance = 1e-4f)
{
    return glm::distance(a, b) < tolerance;
}

bool isNear(const glm::mat4& a, const glm::mat4& b)
{
    for (int i = 0; i < 4; ++i)
    {
        if (glm::any(glm::greaterThan(glm::abs(a[i] - b[i]), glm::vec4(1e-5f))))
        {
            return false;
        }
    }
    return true;
}

// the view is 2 / zoom wide and its height follows the viewport
void runMatrixChecks()
{
    for (float zoom : { 0.15f, 1.0f, 2.5f })
    {
        for (const glm::ivec2& size : { glm::ivec2(300, 600), glm::ivec2(500, 500), glm::ivec2(1600, 900) })
        {
            Camera camera(size.x, size.y, zoom);
            const float w = 1.0f / zoom;
            const float h = w / (static_cast<float>(size.x) / static_cast<float>(size.y));
            CHECK(isNear(camera.getProjection(), glm::ortho(-w, w, -h, h, -1000.0f, 1000.0f)));
            CHECK(camera.getView() == glm::mat4(1.0f));

            camera.setPosition(glm::vec2(3.0f, -2.0f));
            CHECK(isNear(camera.getView(), glm::translate(glm::mat4(1.0f), glm::vec3(-3.0f, 2.0f, 0.0f))));
        }
    }

    Camera camera(500, 500, 1.0f);
    camera.setZoom(2.0f);
    camera.setClipRange(-5.0f, 10.0f);
    camera.resize(1000, 500);
    CHECK(camera.getNear() == -5.0f && camera.getFar() == 10.0f);
    CHECK(isNear(camera.getProjection(), glm::ortho(-0.5f, 0.5f, -0.25f, 0.25f, -5.0f, 10.0f)));

    std::cout << "camera matrix checks passed" << std::endl;
}

// a scene without a camera still updates and draws
void runNoCameraChecks()
{
    Scene scene;
    scene.addNode(new Button(glm::vec2(0.0f), 0.0f, glm::vec2(1.0f), nullptr, nullptr, nullptr, Collider2D::box(1.0f, 1.0f)));
    Mouse mouse(nullptr);
    scene.update(0.016f, mouse);
    scene.draw();

    std::cout << "no camera checks passed" << std::endl;
}

void runPickingChecks()
{
    Camera camera(800, 400, 0.5f);

    // an 800x400 image centered in an 800x600 window
    camera.setScreenRect(0.0f, 100.0f, 800.0f, 400.0f);
    CHECK(isNear(camera.screenToWorld(glm::vec2(400.0f, 300.0f)), glm::vec2(0.0f)));
    CHECK(isNear(camera.screenToWorld(glm::vec2(0.0f, 100.0f)), glm::vec2(-2.0f, 1.0f)));
    CHECK(isNear(camera.getWindowCorners().at("bottomRight"), glm::vec2(2.0f, -1.0f)));

    camera.setPosition(glm::vec2(1.0f, -0.5f));
    CHECK(isNear(camera.screenToWorld(glm::vec2(400.0f, 300.0f)), glm::vec2(1.0f, -0.5f)));

    // round trips with a moved camera
    for (const glm::vec2& screen : { glm::vec2(0.0f, 100.0f), glm::vec2(123.0f, 456.0f), glm::vec2(800.0f, 500.0f) })
    {
        CHECK(isNear(camera.worldToScreen(camera.screenToWorld(screen)), screen, 1e-2f));
    }

    // buttons and drags are hit the same on every layer, also through a parent
    for (float layer : { -20.0f, 0.0f, 3.5f, 100.0f })
    {
        Scene scene;
        Node2d* parent = new Node2d(glm::vec2(0.5f, 0.0f), 0.3f, glm::vec2(2.0f));
        parent->setLayer(layer);
        Drag* drag = new Drag(glm::vec2(0.2f, 0.1f), 0.0f, glm::vec2(0.25f), nullptr, nullptr, nullptr, Collider2D::box(2.0f, 2.0f));
        drag->setLayer(0.5f);
        parent->addChild(drag);
        scene.addNode(parent);

        const glm::vec2 center(drag->getWorldPosition());
        const glm::vec2 mouse = camera.screenToWorld(camera.worldToScreen(center + glm::vec2(0.1f, 0.0f)));
        drag->updateButton(0.016f, center + glm::vec2(2.0f), false, false, false);
        CHECK(!drag->getIsHovered());

        // pick up, then move
        drag->updateButton(0.016f, mouse, true, true, false);
        CHECK(drag->getIsHovered() && scene.getSelectedDrag() == drag);
        drag->updateButton(0.016f, mouse + glm::vec2(0.3f, 0.2f), false, true, false);
        CHECK(isNear(glm::vec2(drag->getWorldPosition()), center + glm::vec2(0.3f, 0.2f)));
        CHECK(drag->getLayer() == 0.5f);
    }

    std::cout << "mouse picking checks passed" << std::endl;
}

} // namespace

int main()
{
    runMatrixChecks();
    runNoCameraChecks();
    runPickingChecks();
    return 0;
}
