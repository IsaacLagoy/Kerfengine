#include "Harness.h"

#include <stdexcept>
#include <vector>

using namespace kerf;
using namespace kerf::test;

namespace {

using Policy = MeshGeometryServer::DuplicatePolicy;

const char* const SQUARE = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";

std::vector<glm::vec3> triangle(float size)
{
    return { glm::vec3(0.0f), glm::vec3(size, 0.0f, 0.0f), glm::vec3(0.0f, size, 0.0f) };
}

// every test starts empty and leaves the policy of the harness
struct EmptyServer {
    EmptyServer()
    {
        sharedEngine();
        MeshGeometryServer::clear();
    }

    ~EmptyServer()
    {
        MeshGeometryServer::clear();
        MeshGeometryServer::setDuplicatePolicy(Policy::Ignore);
    }
};

} // namespace

TEST_CASE("geometry is loaded from obj files, sources and vertices")
{
    const EmptyServer server;
    MeshGeometryServer::loadGeometry("cube", "resources/mesh/cube.obj");
    const MeshGeometry* cube = MeshGeometryServer::getGeometry("cube");
    CHECK(cube->getVertices().size() == 36);
    CHECK(cube->getLow() == glm::vec3(-1.0f));
    CHECK(cube->getHigh() == glm::vec3(1.0f));

    // faces with more corners are split
    MeshGeometryServer::loadGeometryFromSource("square", SQUARE);
    CHECK(MeshGeometryServer::getGeometry("square")->getVertices().size() == 6);

    MeshGeometryServer::loadGeometry("triangle", triangle(2.0f));
    CHECK(MeshGeometryServer::getGeometry("triangle")->getVertices() == triangle(2.0f));
}

TEST_CASE("broken geometry is rejected and not stored")
{
    const EmptyServer server;
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", std::vector<glm::vec3>()), std::invalid_argument);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", std::vector<glm::vec3>(4)), std::invalid_argument);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("broken", "resources/mesh/missing.obj"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("broken", "v 0 0 0\n"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("broken", "v 0 0 0\nv 1 0 0\nf 1 2 9\n"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::getGeometry("broken"), std::runtime_error);
    CHECK_THROWS_AS(MeshGeometryServer::removeGeometry("broken"), std::runtime_error);
}

TEST_CASE("the duplicate policy decides what happens to a name that is taken")
{
    const EmptyServer server;
    MeshGeometryServer::loadGeometry("shape", triangle(1.0f));
    const MeshGeometry* shape = MeshGeometryServer::getGeometry("shape");
    const MeshSurface surface(shape);
    const Ray ray{ glm::vec3(1.0f, 1.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f) };

    MeshGeometryServer::setDuplicatePolicy(Policy::Error);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("shape", triangle(4.0f)), std::runtime_error);
    MeshGeometryServer::setDuplicatePolicy(Policy::Invalid);
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometry("shape", triangle(4.0f)), std::runtime_error);
    MeshGeometryServer::setDuplicatePolicy(Policy::Ignore);
    MeshGeometryServer::loadGeometry("shape", triangle(4.0f));
    CHECK(shape->getHigh().x == 1.0f);
    CHECK(!surface.raycast(ray, glm::mat4(1.0f)));

    // surfaces that already use it get the new shape
    MeshGeometryServer::setDuplicatePolicy(Policy::Replace);
    MeshGeometryServer::loadGeometry("shape", triangle(4.0f));
    CHECK(MeshGeometryServer::getGeometry("shape") == shape);
    CHECK(shape->getHigh().x == 4.0f);
    CHECK(surface.raycast(ray, glm::mat4(1.0f)));

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(MeshGeometryServer::loadGeometryFromSource("shape", "v 0 0 0\n"), std::runtime_error);
    CHECK(shape->getHigh().x == 4.0f);

    MeshGeometryServer::removeGeometry("shape");
    CHECK_THROWS_AS(MeshGeometryServer::getGeometry("shape"), std::runtime_error);
}
