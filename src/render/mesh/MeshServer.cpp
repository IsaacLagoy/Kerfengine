#include <kerf/render/mesh/MeshServer.h>
#include <kerf/render/mesh/Mesh.h>
#include <memory>
#include <stdexcept>
#include <unordered_map>

#include <kerf/shared/Const.h>


namespace kerf {

// ------------------------------------------------------------
// Initialize static variables
// ------------------------------------------------------------

std::unordered_map<std::string, std::unique_ptr<Mesh>> MeshServer::meshMap;

// ------------------------------------
// MeshServer
// ------------------------------------

void MeshServer::loadMesh(const std::string& meshName, const std::string& objPath)
{
    store(meshName, std::make_unique<Mesh>(meshName, objPath));
}

void MeshServer::loadMeshFromSource(const std::string& meshName, const char* objSrc)
{
    const std::string label = meshName + ".obj";
    store(meshName, std::make_unique<Mesh>(meshName, objSrc, label.c_str()));
}

void MeshServer::store(const std::string& meshName, std::unique_ptr<Mesh> mesh)
{
    std::unique_ptr<Mesh>& stored = meshMap[meshName];
    if (stored)
    {
        // the old buffers leave with mesh
        stored->swap(*mesh);
        return;
    }
    stored = std::move(mesh);
}

Mesh* MeshServer::getMesh(const std::string& meshName)
{
    auto itr = meshMap.find(meshName);
    if (itr == meshMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[MeshServer] " + meshName + " mesh not found!" + ANSI_RESET);
    }
    return itr->second.get();
}

void MeshServer::removeMesh(const std::string& meshName)
{
    auto itr = meshMap.find(meshName);
    if (itr == meshMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[MeshServer] " + meshName + " mesh not found!" + ANSI_RESET);
    }
    meshMap.erase(itr);
}

} // namespace kerf