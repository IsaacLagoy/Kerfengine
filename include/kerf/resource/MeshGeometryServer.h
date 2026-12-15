#pragma once

#include <kerf/resource/MeshGeometry.h>
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>


namespace kerf {

/**
 * @brief Stores the geometry that mesh surfaces share
 *
 * separate from the meshes of the ObjServer, so it can be simpler than what is drawn
 */
class MeshGeometryServer {
public:
    enum class DuplicatePolicy {
        Invalid = 0,
        Error,
        Print,
        Ignore,
        Replace, // surfaces that use the old geometry switch to the new one
        Count
    };

private:
    static std::unordered_map<std::string, std::unique_ptr<MeshGeometry>> geometryMap;
    static DuplicatePolicy duplicatePolicy;

public:
    MeshGeometryServer() = delete;
    ~MeshGeometryServer() = delete;

    // obj files, the path is relative to the executable or absolute
    static void loadGeometry(const std::string& geometryName, const std::string& objPath);
    static void loadGeometryFromSource(const std::string& geometryName, const char* objSrc);

    // three vertices for each triangle, ccw when seen from the front
    static void loadGeometry(const std::string& geometryName, const std::vector<glm::vec3>& vertices);

    // throws if there is none with this name
    static const MeshGeometry* getGeometry(const std::string& geometryName);

    // only once no surface uses it anymore
    static void removeGeometry(const std::string& geometryName);
    static void clear();

    static void setDuplicatePolicy(DuplicatePolicy policy);

private:
    // applies the duplicate policy
    static bool shouldLoad(const std::string& geometryName);
    static void store(const std::string& geometryName, const std::vector<glm::vec3>& vertices);
};

} // namespace kerf
