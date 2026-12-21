#pragma once

#include <glm/glm.hpp>
#include <vector>


namespace kerf {

/**
 * @brief The triangles of a mesh for ray casts, kept on the CPU and never drawn
 */
class MeshGeometry {
private:
    // unique vertices, each used by at least one face
    std::vector<glm::vec3> vertices;

    // three indices into vertices for each triangle, ccw when seen from the front
    std::vector<glm::uvec3> faces;

    // corners of the box around all vertices
    glm::vec3 low;
    glm::vec3 high;

public:
    // throws unless there is at least one face and every index is a vertex, vertices no face uses are dropped
    MeshGeometry(const std::vector<glm::vec3>& vertices, const std::vector<glm::uvec3>& faces);

    const std::vector<glm::vec3>& getVertices() const;
    const std::vector<glm::uvec3>& getFaces() const;
    const glm::vec3& getLow() const;
    const glm::vec3& getHigh() const;
};

} // namespace kerf
