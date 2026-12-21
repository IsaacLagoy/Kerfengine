#include "Harness.h"

#include <functional>
#include <limits>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

using namespace kerf;
using namespace kerf::test;

namespace {

const glm::mat4 IDENTITY(1.0f);
const glm::vec3 X_AXIS(1.0f, 0.0f, 0.0f);
const glm::vec3 Y_AXIS(0.0f, 1.0f, 0.0f);
const glm::vec3 Z_AXIS(0.0f, 0.0f, 1.0f);
const glm::quat TILT = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));

// a surface next to its distance function, negative inside
struct Shape {
    std::string name;
    std::shared_ptr<Surface> surface;
    std::function<float(const glm::vec3&)> distance;
};

float boxDistance(const glm::vec3& point, const glm::vec3& half)
{
    const glm::vec3 outside = glm::abs(point) - half;
    return glm::length(glm::max(outside, glm::vec3(0.0f))) + glm::min(glm::max(outside.x, glm::max(outside.y, outside.z)), 0.0f);
}

std::shared_ptr<const MeshGeometry> cubeGeometry()
{
    sharedEngine();
    MeshGeometryServer::loadGeometry("cube", "resources/mesh/cube.obj");
    return MeshGeometryServer::getGeometry("cube");
}

std::shared_ptr<const MeshGeometry> quadGeometry()
{
    sharedEngine();
    MeshGeometryServer::loadGeometry("quad", "resources/mesh/quad.obj");
    return MeshGeometryServer::getGeometry("quad");
}

std::vector<Shape> solidShapes()
{
    const glm::vec3 half(0.5f, 1.0f, 0.2f);
    return {
        { "box", std::make_shared<BoxSurface>(half * 2.0f), [half](const glm::vec3& p) { return boxDistance(p, half); } },
        { "sphere", std::make_shared<SphereSurface>(0.8f), [](const glm::vec3& p) { return glm::length(p) - 0.8f; } },
        { "capsule", std::make_shared<CapsuleSurface>(0.4f, 2.0f), [](const glm::vec3& p) {
            return glm::length(p - glm::vec3(0.0f, glm::clamp(p.y, -0.6f, 0.6f), 0.0f)) - 0.4f;
        } },
        { "cylinder", std::make_shared<CylinderSurface>(0.6f, 1.4f), [](const glm::vec3& p) {
            const glm::vec2 outside(glm::length(glm::vec2(p.x, p.z)) - 0.6f, glm::abs(p.y) - 0.7f);
            return glm::length(glm::max(outside, glm::vec2(0.0f))) + glm::min(glm::max(outside.x, outside.y), 0.0f);
        } },
        { "mesh", std::make_shared<MeshSurface>(cubeGeometry()), [](const glm::vec3& p) { return boxDistance(p, glm::vec3(1.0f)); } },
    };
}

// plain, turned, stretched, mirrored and sheared by a parent
std::vector<glm::mat4> placements()
{
    std::vector<glm::mat4> matrices = { IDENTITY };
    for (const glm::vec3& scale : { glm::vec3(1.0f), glm::vec3(0.5f, 2.0f, 1.5f), glm::vec3(-1.0f, 0.7f, 1.0f) })
    {
        Node3d parent({ .position = glm::vec3(0.3f, -0.2f, 0.4f), .rotation = TILT, .scale = scale });
        Node3d* child = new Node3d({ .position = glm::vec3(0.1f, 0.2f, 0.0f), .rotation = TILT, .scale = glm::vec3(1.2f, 0.8f, 1.0f) });
        parent.addChild(child);
        matrices.push_back(parent.getModelMatrix());
        matrices.push_back(child->getModelMatrix());
    }
    return matrices;
}

glm::vec3 toLocal(const glm::mat4& matrix, const glm::vec3& world)
{
    return glm::vec3(glm::inverse(matrix) * glm::vec4(world, 1.0f));
}

// the same rays on every run
class RandomRays {
private:
    std::mt19937 generator{ 7 };

public:
    glm::vec3 point(float range)
    {
        std::uniform_real_distribution<float> uniform(-range, range);
        const float x = uniform(generator);
        const float y = uniform(generator);
        const float z = uniform(generator);
        return glm::vec3(x, y, z);
    }

    // starts inside of the shape now and then
    Ray next()
    {
        const glm::vec3 origin = point(3.0f);
        return { origin, glm::normalize(point(1.8f) - origin) };
    }
};

} // namespace

TEST_CASE("every surface is hit where it begins")
{
    struct Expected { glm::vec3 origin; glm::vec3 direction; float distance; glm::vec3 normal; };
    const BoxSurface box(glm::vec3(1.0f, 2.0f, 4.0f));
    const SphereSurface sphere(0.5f);
    const CapsuleSurface capsule(0.5f, 3.0f);
    const CylinderSurface cylinder(0.5f, 3.0f);
    const MeshSurface mesh(cubeGeometry());

    const auto check = [](const Surface& surface, const std::vector<Expected>& cases) {
        for (const Expected& expected : cases)
        {
            CAPTURE(expected.origin);
            const Ray ray{ expected.origin, expected.direction };
            const std::optional<RayHit> hit = surface.raycast(ray, IDENTITY);
            REQUIRE(hit);
            CHECK(hit->distance == near(expected.distance));
            CHECK(hit->position == near(expected.origin + expected.direction * expected.distance));
            CHECK(hit->normal == near(expected.normal));

            // facing away
            CHECK(!surface.raycast({ expected.origin, -expected.direction }, IDENTITY));
        }
    };

    // sizes are complete, not half
    check(box, { { X_AXIS * 5.0f, -X_AXIS, 4.5f, X_AXIS }, { -Y_AXIS * 5.0f, Y_AXIS, 4.0f, -Y_AXIS }, { Z_AXIS * 5.0f, -Z_AXIS, 3.0f, Z_AXIS } });
    check(sphere, { { X_AXIS * 5.0f, -X_AXIS, 4.5f, X_AXIS }, { -Y_AXIS * 5.0f, Y_AXIS, 4.5f, -Y_AXIS } });
    check(capsule, {
        { X_AXIS * 5.0f, -X_AXIS, 4.5f, X_AXIS },
        { Y_AXIS * 5.0f, -Y_AXIS, 3.5f, Y_AXIS },
        { glm::vec3(0.0f, 1.3f, 5.0f), -Z_AXIS, 4.6f, glm::vec3(0.0f, 0.6f, 0.8f) }
    });
    check(cylinder, {
        { glm::vec3(5.0f, 1.4f, 0.0f), -X_AXIS, 4.5f, X_AXIS },
        { glm::vec3(0.4f, 5.0f, 0.0f), -Y_AXIS, 3.5f, Y_AXIS }
    });
    check(mesh, { { glm::vec3(5.0f, 0.3f, 0.2f), -X_AXIS, 4.0f, X_AXIS }, { -Z_AXIS * 5.0f, Z_AXIS, 4.0f, -Z_AXIS } });
}

TEST_CASE("random rays agree with the distance to each shape")
{
    for (const Shape& shape : solidShapes())
    {
        for (const glm::mat4& matrix : placements())
        {
            CAPTURE(shape.name);
            CAPTURE(matrix);
            RandomRays random;
            int hits = 0;
            int misses = 0;
            int wrong = 0;
            for (int i = 0; i < 2000; ++i)
            {
                const Ray ray = random.next();
                const std::optional<RayHit> hit = shape.surface->raycast(ray, matrix);
                const auto distanceAt = [&](float distance) {
                    return shape.distance(toLocal(matrix, ray.origin + ray.direction * distance));
                };

                // the ray does not cross the surface before the hit, or at all without one
                const bool startsInside = distanceAt(0.0f) < 0.0f;
                const float end = hit ? hit->distance : 12.0f;
                bool isValid = !startsInside || hit;
                for (float distance = 0.0f; distance < end - 0.01f; distance += 0.02f)
                {
                    const float outside = distanceAt(distance);
                    isValid = isValid && (startsInside ? outside < 1e-3f : outside > -1e-3f);
                }

                if (hit)
                {
                    // the hit is on the surface and the normal leads out of it
                    const glm::vec3 local = toLocal(matrix, hit->position);
                    const glm::vec3 above = toLocal(matrix, hit->position + hit->normal * 0.01f);
                    isValid = isValid && glm::abs(shape.distance(local)) < 1e-4f && shape.distance(above) > 0.0f;
                    isValid = isValid && glm::length(hit->normal) == near(1.0f);

                    // normals of flat faces and smooth sides are perpendicular, so walking along them stays close
                    const glm::vec3 side = glm::normalize(glm::cross(hit->normal, glm::vec3(0.3f, 0.5f, 0.8f)));
                    const float slide = glm::min(
                        glm::abs(shape.distance(toLocal(matrix, hit->position + side * 1e-2f))),
                        glm::abs(shape.distance(toLocal(matrix, hit->position - side * 1e-2f)))
                    );
                    isValid = isValid && slide < 1e-3f;
                }
                wrong += isValid ? 0 : 1;
                ++(hit ? hits : misses);
            }
            CHECK(wrong == 0);
            CHECK(hits > 100);
            CHECK(misses > 100);
        }
    }
}

TEST_CASE("capsules are smooth where the side meets the round ends")
{
    const CapsuleSurface capsule(0.5f, 3.0f);
    RandomRays random;
    int wrong = 0;
    for (int i = 0; i < 2000; ++i)
    {
        const float angle = static_cast<float>(i);
        const glm::vec3 outward(glm::cos(angle), 0.0f, glm::sin(angle));
        const glm::vec3 seam = outward * 0.5f + Y_AXIS * (i % 2 == 0 ? 1.0f : -1.0f);
        const glm::vec3 origin = seam + outward * 2.0f + random.point(1.0f);
        const std::optional<RayHit> hit = capsule.raycast({ origin, glm::normalize(seam - origin) }, IDENTITY);
        wrong += hit && hit->normal == near(outward, 1e-2f) ? 0 : 1;
    }
    CHECK(wrong == 0);
}

TEST_CASE("distances can be compared between nodes of any size")
{
    const SphereSurface sphere(1.0f);
    const BoxSurface box(glm::vec3(1.0f));
    const Ray ray{ glm::vec3(0.0f, 0.0f, 10.0f), -Z_AXIS };

    const Node3d large({ .position = glm::vec3(0.0f, 0.0f, -20.0f), .scale = glm::vec3(5.0f) });
    const Node3d small({ .scale = glm::vec3(0.01f) });
    CHECK(sphere.raycast(ray, large.getModelMatrix())->distance == near(25.0f));
    CHECK(box.raycast(ray, small.getModelMatrix())->distance == near(9.995f));

    // a longer direction counts in its own length and still ends at the same place
    const std::optional<RayHit> hit = box.raycast({ ray.origin, ray.direction * 4.0f }, small.getModelMatrix());
    REQUIRE(hit);
    CHECK(hit->distance == near(9.995f / 4.0f));
    CHECK(hit->position == near(glm::vec3(0.0f, 0.0f, 0.005f)));
    CHECK(hit->normal == near(Z_AXIS));
}

TEST_CASE("small surfaces are hit from far away")
{
    // orthographic cameras start their rays 1000 in front of them
    const glm::mat4 matrix = Node3d({ .position = glm::vec3(0.5f, -0.3f, 0.0f), .rotation = TILT, .scale = glm::vec3(0.02f) }).getModelMatrix();
    for (const Shape& shape : solidShapes())
    {
        CAPTURE(shape.name);
        const glm::vec3 direction = glm::normalize(glm::vec3(0.2f, -0.3f, -1.0f));
        const glm::vec3 center(matrix[3]);
        const std::optional<RayHit> hit = shape.surface->raycast({ center - direction * 1000.0f, direction }, matrix);
        REQUIRE(hit);
        CHECK(glm::abs(shape.distance(toLocal(matrix, hit->position))) < 0.02f);

        // past the edge, the largest shape reaches 0.035
        CHECK(!shape.surface->raycast({ center + X_AXIS * 0.05f - direction * 1000.0f, direction }, matrix));
    }
}

TEST_CASE("flat surfaces are hit from both sides")
{
    const BoxSurface card(glm::vec3(1.0f, 2.0f, 0.0f));
    const CylinderSurface disc(0.5f, 0.0f);
    const MeshSurface quad(quadGeometry());

    for (float side : { 1.0f, -1.0f })
    {
        CAPTURE(side);
        const std::optional<RayHit> cardHit = card.raycast({ glm::vec3(0.4f, 0.9f, 3.0f * side), -Z_AXIS * side }, IDENTITY);
        REQUIRE(cardHit);
        CHECK(cardHit->distance == near(3.0f));
        CHECK(cardHit->normal == near(Z_AXIS * side));
        CHECK(!card.raycast({ glm::vec3(0.6f, 0.9f, 3.0f * side), -Z_AXIS * side }, IDENTITY));

        const std::optional<RayHit> discHit = disc.raycast({ glm::vec3(0.3f, 3.0f * side, 0.3f), -Y_AXIS * side }, IDENTITY);
        REQUIRE(discHit);
        CHECK(discHit->normal == near(Y_AXIS * side));
        CHECK(!disc.raycast({ glm::vec3(0.4f, 3.0f * side, 0.4f), -Y_AXIS * side }, IDENTITY));

        // a mesh keeps the side its triangles face
        const std::optional<RayHit> quadHit = quad.raycast({ glm::vec3(0.9f, -0.9f, 3.0f * side), -Z_AXIS * side }, IDENTITY);
        REQUIRE(quadHit);
        CHECK(quadHit->distance == near(3.0f));
        CHECK(quadHit->normal == near(Z_AXIS));
        CHECK(!quad.raycast({ glm::vec3(1.1f, -0.9f, 3.0f * side), -Z_AXIS * side }, IDENTITY));
    }

    // along the plane, but not in it
    CHECK(!card.raycast({ glm::vec3(5.0f, 0.0f, 0.1f), -X_AXIS }, IDENTITY));
    CHECK(!quad.raycast({ glm::vec3(5.0f, 0.0f, 0.1f), -X_AXIS }, IDENTITY));
}

TEST_CASE("meshes have no gaps between their triangles")
{
    // a fan around a vertex that is not at a round number
    const glm::vec3 center(0.123f, 0.0457f, 0.3f);
    const int count = 23;
    const auto rim = [&](int i) {
        const float angle = glm::two_pi<float>() * static_cast<float>(i % count) / static_cast<float>(count);
        return glm::vec3(glm::cos(angle), glm::sin(angle), 0.0f);
    };
    std::vector<glm::vec3> vertices = { center };
    std::vector<glm::uvec3> faces;
    for (int i = 0; i < count; ++i)
    {
        vertices.push_back(rim(i));
        faces.push_back(glm::uvec3(0, 1 + i, 1 + (i + 1) % count));
    }
    MeshGeometryServer::loadGeometry("fan", vertices, faces);
    const MeshSurface fan(MeshGeometryServer::getGeometry("fan"));

    // aimed at points on the shared edges, from everywhere above
    RandomRays random;
    std::uniform_real_distribution<float> uniform(0.0f, 0.95f);
    std::mt19937 generator(11);
    int gaps = 0;
    for (int i = 0; i < 100000; ++i)
    {
        const glm::vec3 target = glm::mix(center, rim(i % count), uniform(generator));
        const glm::vec3 origin = random.point(1.0f) + Z_AXIS * 4.0f;
        gaps += fan.raycast({ origin, target - origin }, IDENTITY) ? 0 : 1;
    }
    CHECK(gaps == 0);

    // the middle of a quad is on its diagonal
    CHECK(MeshSurface(quadGeometry()).raycast({ Z_AXIS, -Z_AXIS }, IDENTITY));
}

TEST_CASE("the nearest triangle of a mesh is hit")
{
    sharedEngine();
    MeshGeometryServer::loadGeometry("concave", "resources/mesh/concave.obj");
    const MeshSurface concave(MeshGeometryServer::getGeometry("concave"));
    CHECK(concave.raycast({ glm::vec3(0.0f, 0.0f, 1.0f), -Z_AXIS }, IDENTITY));
    CHECK(!concave.raycast({ glm::vec3(0.6f, 0.0f, 1.0f), -Z_AXIS }, IDENTITY)); // in the notch

    // two layers, the far one is stored first
    const auto triangle = [](float z) {
        return std::vector<glm::vec3>{ glm::vec3(-1.0f, -1.0f, z), glm::vec3(1.0f, -1.0f, z), glm::vec3(0.0f, 1.0f, z) };
    };
    std::vector<glm::vec3> layers = triangle(-1.0f);
    const std::vector<glm::vec3> front = triangle(1.0f);
    layers.insert(layers.end(), front.begin(), front.end());
    MeshGeometryServer::loadGeometry("layers", layers, { glm::uvec3(0, 1, 2), glm::uvec3(3, 4, 5) });
    const MeshSurface surface(MeshGeometryServer::getGeometry("layers"));
    CHECK(surface.raycast({ Z_AXIS * 3.0f, -Z_AXIS }, IDENTITY)->distance == near(2.0f));
    CHECK(surface.raycast({ glm::vec3(0.0f), -Z_AXIS }, IDENTITY)->distance == near(1.0f));
    CHECK(!surface.raycast({ -Z_AXIS * 2.0f, -Z_AXIS }, IDENTITY));
}

TEST_CASE("nothing is hit without a size or a direction")
{
    // scaled to zero by itself, and by a turned parent
    const Node3d flat({ .rotation = TILT, .scale = glm::vec3(0.0f) });
    Node3d parent({ .rotation = TILT, .scale = glm::vec3(0.0f, 1.0f, 1.0f) });
    Node3d* child = new Node3d({ .rotation = TILT });
    parent.addChild(child);

    for (const Shape& shape : solidShapes())
    {
        CAPTURE(shape.name);
        CHECK(!shape.surface->raycast({ Z_AXIS * 5.0f, -Z_AXIS }, flat.getModelMatrix()));
        CHECK(!shape.surface->raycast({ Z_AXIS * 5.0f, -Z_AXIS }, child->getModelMatrix()));
        CHECK(!shape.surface->raycast({ glm::vec3(0.0f), glm::vec3(0.0f) }, IDENTITY));
        CHECK(shape.surface->raycast({ Z_AXIS * 5.0f, -Z_AXIS }, Node3d({ .scale = glm::vec3(1e-3f) }).getModelMatrix()));
    }
}

TEST_CASE("surfaces reject sizes that make no shape")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK_THROWS_AS(BoxSurface(glm::vec3(1.0f, -1.0f, 1.0f)), std::invalid_argument);
    CHECK_THROWS_AS(BoxSurface(glm::vec3(1.0f, 1.0f, nan)), std::invalid_argument);
    CHECK_THROWS_AS(SphereSurface(0.0f), std::invalid_argument);
    CHECK_THROWS_AS(SphereSurface{nan}, std::invalid_argument);
    CHECK_THROWS_AS(CapsuleSurface(0.0f, 1.0f), std::invalid_argument);
    CHECK_THROWS_AS(CapsuleSurface(1.0f, 1.5f), std::invalid_argument);
    CHECK_THROWS_AS(CylinderSurface(0.0f, 1.0f), std::invalid_argument);
    CHECK_THROWS_AS(CylinderSurface(1.0f, -1.0f), std::invalid_argument);
    CHECK_THROWS_AS(MeshSurface(nullptr), std::invalid_argument);

    // as short as it gets, which is a sphere
    CHECK(CapsuleSurface(1.0f, 2.0f).raycast({ Y_AXIS * 3.0f, -Y_AXIS }, IDENTITY)->distance == near(2.0f));
}

TEST_CASE("surfaces are hit where the node is drawn")
{
    struct Drawn { std::string name; std::shared_ptr<Surface> surface; Mesh* mesh; };
    sharedEngine();
    MeshServer::loadMesh("test cube", "resources/mesh/cube.obj");
    const std::vector<Drawn> shapes = {
        { "flat box", std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)), TestApp::quad() },
        { "quad", std::make_shared<MeshSurface>(quadGeometry()), TestApp::quad() },
        { "box", std::make_shared<BoxSurface>(glm::vec3(2.0f)), MeshServer::getMesh("test cube") },
        { "cube", std::make_shared<MeshSurface>(cubeGeometry()), MeshServer::getMesh("test cube") },
    };

    const OrthographicProjection orthographic(1.0f);
    const PerspectiveProjection perspective(glm::radians(60.0f));
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective })
    {
        for (const Drawn& shape : shapes)
        {
            CAPTURE(shape.name);
            TestApp app({ .size = glm::ivec2(200, 100) });

            // a turned camera, and a node that is sheared and off layer 0
            Camera3d* camera = new Camera3d({
                .position = glm::vec3(0.8f, 0.1f, 1.8f),
                .rotation = glm::angleAxis(0.4f, Y_AXIS),
                .projection = *projection
            });
            app.scene.addNode(camera);
            app.scene.setCamera(camera);
            Node3d* parent = new Node3d({ .scale = glm::vec3(1.5f, 1.0f, 1.0f) });
            Model3d* model = new Model3d({
                .position = glm::vec3(0.1f, 0.1f, 0.4f),
                .rotation = TILT,
                .scale = glm::vec3(0.2f),
                .color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
                .mesh = shape.mesh,
                .material = TestApp::white()
            });
            parent->addChild(model);
            app.scene.addNode(parent);
            app.step();

            const PixelData screen = app.engine.readScreen();
            const glm::vec4 background = screen.at(0, 0);
            int drawn = 0;
            int wrong = 0;
            for (int y = 0; y < screen.height; ++y)
            {
                for (int x = 0; x < screen.width; ++x)
                {
                    const Ray ray = camera->screenToRay(app.engine.getViewport(), glm::vec2(x, y) + 0.5f);
                    const bool isDrawn = screen.at(x, y) != near(background, 0.01f);
                    const bool isHit = shape.surface->raycast(ray, model->getModelMatrix()).has_value();
                    drawn += isDrawn ? 1 : 0;
                    wrong += isDrawn == isHit ? 0 : 1;
                }
            }
            CHECK(drawn > 300);

            // pixels right on the edge may round either way
            CHECK(wrong <= 4);
        }
    }
}
