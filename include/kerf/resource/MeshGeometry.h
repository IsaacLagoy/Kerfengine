#pragma once

#include <glm/glm.hpp>
#include <vector>


namespace kerf {

/**
 * @brief The triangles of a mesh for ray casts, kept on the CPU and never drawn
 */
class MeshGeometry {
private:
    // three for each triangle, ccw when seen from the front
    std::vector<glm::vec3> vertices;

    // corners of the box around all vertices
    glm::vec3 low;
    glm::vec3 high;

public:
    // throws unless there is at least one triangle and none is missing a vertex
    explicit MeshGeometry(const std::vector<glm::vec3>& vertices);

    const std::vector<glm::vec3>& getVertices() const;
    const glm::vec3& getLow() const;
    const glm::vec3& getHigh() const;
};

} // namespace kerf
