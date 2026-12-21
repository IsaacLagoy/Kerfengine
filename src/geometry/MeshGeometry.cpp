#include <kerf/geometry/MeshGeometry.h>
#include <kerf/shared/Const.h>
#include <stdexcept>


namespace kerf {

MeshGeometry::MeshGeometry(const std::vector<glm::vec3>& vertices, const std::vector<glm::uvec3>& faces) :
    faces(faces),
    low(INFINITY_FLOAT),
    high(-INFINITY_FLOAT)
{
    if (faces.empty())
    {
        throw std::invalid_argument(ANSI_RED + "[MeshGeometry] needs at least one face" + ANSI_RESET);
    }

    std::vector<bool> isUsed(vertices.size(), false);
    for (const glm::uvec3& face : faces)
    {
        for (glm::length_t k = 0; k < 3; ++k)
        {
            if (face[k] >= vertices.size())
            {
                throw std::invalid_argument(ANSI_RED + "[MeshGeometry] has a face with a missing vertex" + ANSI_RESET);
            }
            isUsed[face[k]] = true;
        }
    }

    // unused vertices would stretch the bounds and anything built from the vertices alone
    std::vector<glm::uint> remap(vertices.size(), 0);
    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
        if (!isUsed[i])
        {
            continue;
        }
        remap[i] = static_cast<glm::uint>(this->vertices.size());
        this->vertices.push_back(vertices[i]);
        low = glm::min(low, vertices[i]);
        high = glm::max(high, vertices[i]);
    }
    for (glm::uvec3& face : this->faces)
    {
        face = glm::uvec3(remap[face.x], remap[face.y], remap[face.z]);
    }
}

const std::vector<glm::vec3>& MeshGeometry::getVertices() const
{
    return vertices;
}

const std::vector<glm::uvec3>& MeshGeometry::getFaces() const
{
    return faces;
}

const glm::vec3& MeshGeometry::getLow() const
{
    return low;
}

const glm::vec3& MeshGeometry::getHigh() const
{
    return high;
}

} // namespace kerf
