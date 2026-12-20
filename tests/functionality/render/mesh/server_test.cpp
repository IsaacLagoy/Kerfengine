#include "Harness.h"

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a mesh name that is taken is replaced in place")
{
    sharedEngine();
    MeshServer::loadMesh("replaced", "resources/mesh/quad.obj");
    Mesh* mesh = MeshServer::getMesh("replaced");
    CHECK(mesh->getVertices().size() == 4);

    MeshServer::loadMesh("replaced", "resources/mesh/cube.obj");
    CHECK(MeshServer::getMesh("replaced") == mesh);
    CHECK(mesh->getVertices().size() == 8);

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(MeshServer::loadMesh("replaced", "resources/mesh/missing.obj"), std::runtime_error);
    CHECK(mesh->getVertices().size() == 8);

    MeshServer::removeMesh("replaced");
}
