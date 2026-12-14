#include "Harness.h"

using namespace kerf;
using namespace kerf::test;

namespace {

constexpr int SIZE = 64;

// renders one node and reads the color and normal at the center of the image
void renderCenter(Node3d* node, glm::vec4& color, glm::vec3& normal)
{
    const Target target(TargetSize::fromPixels(SIZE, SIZE), Filter::Nearest, {
        TargetPlane("uColor", Format::RGBA8),
        TargetPlane("uNormal", Format::RGB16F),
        TargetPlane("uDepth", Format::Depth24)
    });

    TestApp app({ .size = glm::ivec2(SIZE) });
    app.scene.addNode(node);
    app.engine.scenePass(target);

    color = target.readPlane("uColor").at(SIZE / 2, SIZE / 2);
    normal = glm::vec3(target.readPlane("uNormal").at(SIZE / 2, SIZE / 2));
}

} // namespace

// 2d and 3d models share the default shader, so they give the same color and normal
TEST_CASE("default shader color and normal")
{
    // the engine has to exist before its resources
    sharedEngine();
    Mesh* mesh = TestApp::quad();
    Material* material = TestApp::white();

    const glm::vec4 red(1.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec3 forward(0.0f, 0.0f, 1.0f);
    const glm::quat tilt = glm::angleAxis(0.6f, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::vec4 color;
    glm::vec3 normal;

    // flat, turned and mirrored models face the camera
    for (const glm::vec2& scale : { glm::vec2(1.0f), glm::vec2(0.5f, 2.0f), glm::vec2(-1.0f, 1.0f) })
    {
        Model2d* model = new Model2d(glm::vec2(0.0f), 0.4f, scale, mesh, material, nullptr);
        model->setColor(red);
        renderCenter(model, color, normal);
        CHECK(color == near(red, 0.01f));
        CHECK(normal == near(forward, 0.01f));
    }

    // tilted models report their real normal
    Model2d* flat = new Model2d(glm::vec2(0.0f), 0.0f, glm::vec2(1.0f), mesh, material, nullptr);
    flat->setRotation(tilt);
    flat->setColor(red);
    renderCenter(flat, color, normal);
    CHECK(color == near(red, 0.01f));
    CHECK(normal == near(tilt * forward, 0.01f));

    Model3d* solid = new Model3d(glm::vec3(0.0f), tilt, glm::vec3(1.0f), mesh, material, nullptr);
    solid->setColor(red);
    renderCenter(solid, color, normal);
    CHECK(color == near(red, 0.01f));
    CHECK(normal == near(tilt * forward, 0.01f));
}
