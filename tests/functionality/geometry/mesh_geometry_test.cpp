#include "Harness.h"

#include <memory>
#include <stdexcept>
#include <vector>

using namespace kerf;
using namespace kerf::test;

namespace {

const char* const SQUARE = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";

const std::vector<glm::uvec3> ONE_FACE = { glm::uvec3(0, 1, 2) };

std::vector<glm::vec3> triangle(float size)
{
    return { glm::vec3(0.0f), glm::vec3(size, 0.0f, 0.0f), glm::vec3(0.0f, size, 0.0f) };
}

// every test starts and ends empty
struct EmptyServer {
    EmptyServer()
    {
        sharedEngine();
        MeshGeometryServer::clear();
    }

    ~EmptyServer()
    {
        MeshGeometryServer::clear();
    }
};

} // namespace

TEST_CASE("geometry is loaded from obj files, sources and vertices")
{
    const EmptyServer server;
    MeshGeometryServer::loadGeometry("cube", "resources/mesh/cube.obj");
    std::shared_ptr<const MeshGeometry> cube = MeshGeometryServer::getGeometry("cube");
    CHECK(cube->getVertices().size() == 8);
    CHECK(cube->getFaces().size() == 12);
    CHECK(cube->getLow() == glm::vec3(-1.0f));
    CHECK(cube->getHigh() == glm::vec3(1.0f));

    // faces with more corners are split, and the halves share the corners on the cut
    MeshGeometryServer::loadGeometryFromSource("square", SQUARE);
    std::shared_ptr<const MeshGeometry> square = MeshGeometryServer::getGeometry("square");
    CHECK(square->getVertices().size() == 4);
    CHECK(square->getFaces().size() == 2);

    MeshGeometryServer::loadGeometry("triangle", triangle(2.0f), ONE_FACE);
    CHECK(MeshGeometryServer::getGeometry("triangle")->getVertices() == triangle(2.0f));
    CHECK(MeshGeometryServer::getGeometry("triangle")->getFaces() == ONE_FACE);
}

TEST_CASE("vertices that no face uses are dropped")
{
    const EmptyServer server;

    // the faces are renumbered to match, keeping the order of the vertices
    std::vector<glm::vec3> vertices = triangle(1.0f);
    vertices.insert(vertices.begin() + 1, glm::vec3(9.0f));
    MeshGeometryServer::loadGeometry("sparse", vertices, { glm::uvec3(3, 0, 2) });
    std::shared_ptr<const MeshGeometry> sparse = MeshGeometryServer::getGeometry("sparse");
    CHECK(sparse->getVertices() == triangle(1.0f));
    CHECK(sparse->getFaces() == std::vector<glm::uvec3>{ glm::uvec3(2, 0, 1) });
    CHECK(sparse->getHigh() == glm::vec3(1.0f, 1.0f, 0.0f));

    MeshGeometryServer::loadGeometryFromSource("loose", "v 9 9 9\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 2 3 4\n");
    std::shared_ptr<const MeshGeometry> loose = MeshGeometryServer::getGeometry("loose");
    CHECK(loose->getVertices() == triangle(1.0f));
    CHECK(loose->getFaces() == ONE_FACE);
    CHECK(loose->getHigh() == glm::vec3(1.0f, 1.0f, 0.0f));
}

TEST_CASE("broken geometry is rejected and not stored")
{
    const EmptyServer server;
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", triangle(1.0f), {}), std::invalid_argument);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", triangle(1.0f), { glm::uvec3(0, 1, 3) }), std::invalid_argument);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", {}, ONE_FACE), std::invalid_argument);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", "resources/mesh/missing.obj"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("broken", "v 0 0 0\n"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("broken", "v 0 0 0\nv 1 0 0\nf 1 2 9\n"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::getGeometry("broken"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::removeGeometry("broken"), std::runtime_error);
}

TEST_CASE("a name that is taken is replaced in place")
{
    const EmptyServer server;
    MeshGeometryServer::loadGeometry("shape", triangle(1.0f), ONE_FACE);
    std::shared_ptr<const MeshGeometry> shape = MeshGeometryServer::getGeometry("shape");
    const MeshSurface surface(shape);
    const Ray ray{ glm::vec3(1.0f, 1.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f) };
    CHECK(!surface.raycast(ray, glm::mat4(1.0f)));

    // surfaces that already use it get the new shape
    MeshGeometryServer::loadGeometry("shape", triangle(4.0f), ONE_FACE);
    CHECK(MeshGeometryServer::getGeometry("shape") == shape);
    CHECK(shape->getHigh().x == 4.0f);
    CHECK(surface.raycast(ray, glm::mat4(1.0f)));

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("shape", "v 0 0 0\n"), std::runtime_error);
    CHECK(shape->getHigh().x == 4.0f);

    MeshGeometryServer::removeGeometry("shape");
    CHECK_THROWS_AS(MeshGeometryServer::getGeometry("shape"), std::runtime_error);
}

TEST_CASE("surfaces keep the geometry they use until they are gone")
{
    const EmptyServer server;
    const Ray ray{ glm::vec3(0.2f, 0.2f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f) };
    MeshGeometryServer::loadGeometry("shape", triangle(1.0f), ONE_FACE);
    const std::weak_ptr<const MeshGeometry> shape = MeshGeometryServer::getGeometry("shape");
    auto surface = std::make_unique<MeshSurface>(MeshGeometryServer::getGeometry("shape"));

    MeshGeometryServer::removeGeometry("shape");
    CHECK(!shape.expired());
    CHECK(surface->raycast(ray, glm::mat4(1.0f)));

    // the name loads as new geometry, and the surface keeps the old one
    MeshGeometryServer::loadGeometry("shape", triangle(0.1f), ONE_FACE);
    const std::weak_ptr<const MeshGeometry> small = MeshGeometryServer::getGeometry("shape");
    CHECK(small.lock() != shape.lock());
    CHECK(surface->raycast(ray, glm::mat4(1.0f)));

    // freed with the last surface, or with the server when no surface uses it
    surface.reset();
    CHECK(shape.expired());
    MeshGeometryServer::removeGeometry("shape");
    CHECK(small.expired());

    MeshGeometryServer::loadGeometry("cleared", triangle(1.0f), ONE_FACE);
    const MeshSurface kept(MeshGeometryServer::getGeometry("cleared"));
    MeshGeometryServer::clear();
    CHECK(kept.raycast(ray, glm::mat4(1.0f)));
}
