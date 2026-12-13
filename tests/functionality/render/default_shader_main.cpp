#include <kerf/kerf.h>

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

constexpr int SIZE = 64;

// renders one node and reads the color and normal at the center of the image
void renderCenter(Engine& engine, Node3d* node, glm::vec4& color, glm::vec3& normal)
{
    const Target target(TargetSize::fromPixels(SIZE, SIZE), Filter::Nearest, {
        TargetPlane("uColor", Format::RGBA8, glm::vec4(0.0f), false),
        TargetPlane("uNormal", Format::RGB16F, glm::vec4(0.0f), false),
        TargetPlane("uDepth", Format::Depth24, glm::vec4(1.0f), false)
    });
    target.ensureSize(SIZE, SIZE);
    target.clearPlane("uColor");
    target.clearPlane("uNormal");
    target.clearPlane("uDepth");

    Camera camera(SIZE, SIZE, 1.0f);
    Scene scene;
    scene.setCamera(&camera);
    scene.addNode(node);
    engine.setScene(&scene);
    engine.scenePass(target);
    engine.setScene(nullptr);

    glm::vec4 normalTexel(0.0f);
    target.beginOutput();
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(SIZE / 2, SIZE / 2, 1, 1, GL_RGBA, GL_FLOAT, &color[0]);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glReadPixels(SIZE / 2, SIZE / 2, 1, 1, GL_RGBA, GL_FLOAT, &normalTexel[0]);
    target.endOutput();
    normal = glm::vec3(normalTexel);
}

// 2d and 3d models share the default shader, so they give the same color and normal
void runDefaultShaderChecks(Engine& engine, Mesh* mesh, Material* material)
{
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
        renderCenter(engine, model, color, normal);
        CHECK(glm::distance(color, red) < 0.01f);
        CHECK(glm::distance(normal, forward) < 0.01f);
    }

    // tilted models report their real normal
    Model2d* flat = new Model2d(glm::vec2(0.0f), 0.0f, glm::vec2(1.0f), mesh, material, nullptr);
    flat->setRotation(tilt);
    flat->setColor(red);
    renderCenter(engine, flat, color, normal);
    CHECK(glm::distance(color, red) < 0.01f);
    CHECK(glm::distance(normal, tilt * forward) < 0.01f);

    Model3d* solid = new Model3d(glm::vec3(0.0f), tilt, glm::vec3(1.0f), mesh, material, nullptr);
    solid->setColor(red);
    renderCenter(engine, solid, color, normal);
    CHECK(glm::distance(color, red) < 0.01f);
    CHECK(glm::distance(normal, tilt * forward) < 0.01f);

    std::cout << "default shader checks passed" << std::endl;
}

} // namespace

int main()
{
    Engine engine(SIZE, SIZE);
    ObjServer::loadMesh("quad", "resources/mesh/quad.obj");
    Material material(TextureServer::getTexture("white"));

    runDefaultShaderChecks(engine, ObjServer::getMesh("quad"), &material);
    return 0;
}
