#include <kerf/geometry/MeshGeometry.h>
#include <kerf/shared/Const.h>
#include <stdexcept>


namespace kerf {

MeshGeometry::MeshGeometry(const std::vector<glm::vec3>& vertices) :
    vertices(vertices),
    low(INFINITY_FLOAT),
    high(-INFINITY_FLOAT)
{
    if (vertices.empty() || vertices.size() % 3 != 0)
    {
        throw std::invalid_argument(ANSI_RED + "[MeshGeometry] needs three vertices for each triangle" + ANSI_RESET);
    }

    for (const glm::vec3& vertex : vertices)
    {
        low = glm::min(low, vertex);
        high = glm::max(high, vertex);
    }
}

const std::vector<glm::vec3>& MeshGeometry::getVertices() const
{
    return vertices;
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
