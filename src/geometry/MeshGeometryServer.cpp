#include <kerf/geometry/MeshGeometryServer.h>
#include <kerf/shared/Const.h>
#include <kerf/shared/Files.h>
#include <tiny_obj_loader.h>
#include <sstream>
#include <stdexcept>


namespace kerf {

// ------------------------------------------------------------
// Initialize static variables
// ------------------------------------------------------------

std::unordered_map<std::string, std::shared_ptr<MeshGeometry>> MeshGeometryServer::geometryMap;

namespace {

// the loader splits faces into triangles
MeshGeometry readGeometry(const std::string& objSrc, const std::string& label)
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

    const std::size_t vertexCount = attrib.vertices.size() / 3;
    std::vector<glm::vec3> vertices(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i)
    {
        vertices[i] = glm::vec3(attrib.vertices[3 * i], attrib.vertices[3 * i + 1], attrib.vertices[3 * i + 2]);
    }

    std::vector<glm::uvec3> faces;
    for (const tinyobj::shape_t& shape : shapes)
    {
        const std::vector<tinyobj::index_t>& indices = shape.mesh.indices;
        for (std::size_t i = 0; i + 3 <= indices.size(); i += 3)
        {
            glm::uvec3 face;
            for (glm::length_t k = 0; k < 3; ++k)
            {
                // the loader does not check this
                const int index = indices[i + static_cast<std::size_t>(k)].vertex_index;
                if (index < 0 || static_cast<std::size_t>(index) >= vertexCount)
                {
                    throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + label + " has a face with a missing vertex!" + ANSI_RESET);
                }
                face[k] = static_cast<glm::uint>(index);
            }
            faces.push_back(face);
        }
    }
    if (faces.empty())
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + label + " has no faces!" + ANSI_RESET);
    }
    return MeshGeometry(vertices, faces);
}

} // namespace

// ------------------------------------------------------------
// MeshGeometryServer
// ------------------------------------------------------------

void MeshGeometryServer::loadGeometry(const std::string& geometryName, const std::string& objPath)
{
    const std::string resolved = Files::resolvePath(objPath);
    store(geometryName, readGeometry(Files::readTextFile(resolved), resolved));
}

void MeshGeometryServer::loadGeometryFromSource(const std::string& geometryName, const char* objSrc)
{
    store(geometryName, readGeometry(objSrc, geometryName));
}

void MeshGeometryServer::loadGeometry(const std::string& geometryName, const std::vector<glm::vec3>& vertices, const std::vector<glm::uvec3>& faces)
{
    store(geometryName, MeshGeometry(vertices, faces));
}

std::shared_ptr<const MeshGeometry> MeshGeometryServer::getGeometry(const std::string& geometryName)
{
    const auto itr = geometryMap.find(geometryName);
    if (itr == geometryMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[MeshGeometryServer] " + geometryName + " geometry not found!" + ANSI_RESET);
    }
    return itr->second;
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

void MeshGeometryServer::store(const std::string& geometryName, MeshGeometry geometry)
{
    std::shared_ptr<MeshGeometry>& stored = geometryMap[geometryName];
    if (stored)
    {
        // keeps the object that surfaces share
        *stored = std::move(geometry);
        return;
    }
    stored = std::make_shared<MeshGeometry>(std::move(geometry));
}

} // namespace kerf
