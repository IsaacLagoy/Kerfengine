#pragma once

#include <kerf/geometry/MeshGeometry.h>
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>


namespace kerf {

/**
 * @brief Stores the geometry that mesh surfaces share
 *
 * separate from the meshes of the MeshServer, so it can be simpler than what is drawn
 */
class MeshGeometryServer {
private:
    static std::unordered_map<std::string, std::shared_ptr<MeshGeometry>> geometryMap;

public:
    MeshGeometryServer() = delete;
    ~MeshGeometryServer() = delete;

    // obj files, the path is relative to the executable or absolute
    static void loadGeometry(const std::string& geometryName, const std::string& objPath);
    static void loadGeometryFromSource(const std::string& geometryName, const char* objSrc);

    // three indices into vertices for each triangle, ccw when seen from the front
    static void loadGeometry(const std::string& geometryName, const std::vector<glm::vec3>& vertices, const std::vector<glm::uvec3>& faces);

    // throws if there is none with this name
    static std::shared_ptr<const MeshGeometry> getGeometry(const std::string& geometryName);

    // surfaces that use it keep it until they are gone
    static void removeGeometry(const std::string& geometryName);
    static void clear();

private:
    // a taken name is replaced in place, so surfaces that use it switch to the new one
    static void store(const std::string& geometryName, MeshGeometry geometry);
};

} // namespace kerf
