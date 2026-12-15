#include <kerf/resource/MeshGeometryServer.h>
#include <kerf/shared/Const.h>
#include <kerf/shared/Files.h>
#include <tiny_obj_loader.h>
#include <iostream>
#include <sstream>
#include <stdexcept>


namespace kerf {

// ------------------------------------------------------------
// Initialize static variables
// ------------------------------------------------------------

std::unordered_map<std::string, std::unique_ptr<MeshGeometry>> MeshGeometryServer::geometryMap;
MeshGeometryServer::DuplicatePolicy MeshGeometryServer::duplicatePolicy = MeshGeometryServer::DuplicatePolicy::Print;

namespace {

// the loader splits faces into triangles
std::vector<glm::vec3> readTriangles(const std::string& objSrc, const std::string& label)
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warning;
    std::string error;

    std::istringstream in(objSrc);
    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warning, &error, &in))
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + label + " failed to load! " + error + ANSI_RESET);
    }

    std::vector<glm::vec3> vertices;
    for (const tinyobj::shape_t& shape : shapes)
    {
        for (const tinyobj::index_t& index : shape.mesh.indices)
        {
            // the loader does not check this
            if (index.vertex_index < 0 || static_cast<std::size_t>(index.vertex_index) >= attrib.vertices.size() / 3)
            {
                throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + label + " has a face with a missing vertex!" + ANSI_RESET);
            }
            const float* vertex = &attrib.vertices[3 * static_cast<std::size_t>(index.vertex_index)];
            vertices.push_back(glm::vec3(vertex[0], vertex[1], vertex[2]));
        }
    }
    if (vertices.empty())
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + label + " has no faces!" + ANSI_RESET);
    }
    return vertices;
}

} // namespace

// ------------------------------------------------------------
// MeshGeometryServer
// ------------------------------------------------------------

void MeshGeometryServer::loadGeometry(const std::string& geometryName, const std::string& objPath)
{
    if (shouldLoad(geometryName))
    {
        const std::string resolved = Files::resolvePath(objPath);
        store(geometryName, readTriangles(Files::readTextFile(resolved), resolved));
    }
}

void MeshGeometryServer::loadGeometryFromSource(const std::string& geometryName, const char* objSrc)
{
    if (shouldLoad(geometryName))
    {
        store(geometryName, readTriangles(objSrc, geometryName));
    }
}

void MeshGeometryServer::loadGeometry(const std::string& geometryName, const std::vector<glm::vec3>& vertices)
{
    if (shouldLoad(geometryName))
    {
        store(geometryName, vertices);
    }
}

const MeshGeometry* MeshGeometryServer::getGeometry(const std::string& geometryName)
{
    const auto itr = geometryMap.find(geometryName);
    if (itr == geometryMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + geometryName + " geometry not found!" + ANSI_RESET);
    }
    return itr->second.get();
}

void MeshGeometryServer::removeGeometry(const std::string& geometryName)
{
    if (geometryMap.erase(geometryName) == 0)
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + geometryName + " geometry not found!" + ANSI_RESET);
    }
}

void MeshGeometryServer::clear()
{
    geometryMap.clear();
}

void MeshGeometryServer::setDuplicatePolicy(DuplicatePolicy policy)
{
    duplicatePolicy = policy;
}

bool MeshGeometryServer::shouldLoad(const std::string& geometryName)
{
    if (!geometryMap.contains(geometryName))
    {
        return true;
    }

    switch (duplicatePolicy)
    {
        case DuplicatePolicy::Error:
            throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + geometryName + " geometry already exists!" + ANSI_RESET);

        case DuplicatePolicy::Print:
            std::cerr << ANSI_YELLOW << "[MeshGeometryServer] " + geometryName + " geometry already exists!" << ANSI_RESET << std::endl;
            return false;

        case DuplicatePolicy::Ignore:
            return false;

        case DuplicatePolicy::Replace:
            return true;

        default:
            throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] invalid duplicate policy!" + ANSI_RESET);
    }
}

void MeshGeometryServer::store(const std::string& geometryName, const std::vector<glm::vec3>& vertices)
{
    auto geometry = std::make_unique<MeshGeometry>(vertices);
    std::unique_ptr<MeshGeometry>& stored = geometryMap[geometryName];
    if (stored)
    {
        // keeps the address that surfaces point to
        *stored = std::move(*geometry);
        return;
    }
    stored = std::move(geometry);
}

} // namespace kerf
