#pragma once

#include <kerf/resource/Mesh.h>
#include <unordered_map>
#include <memory>
#include <string>

namespace kerf {

// -----------------------------------------------------
// ObjServer Class
// -----------------------------------------------------

/**
 * @brief 
 * 
 */
class ObjServer {
private:
    // stores all meshes for the program 
    static std::unordered_map<std::string, std::unique_ptr<Mesh>> meshMap;

    // a taken name is replaced in place, so pointers to the old mesh stay valid
    static void store(const std::string& meshName, std::unique_ptr<Mesh> mesh);

public:
    // static only class, do not create an instances
    ObjServer() = delete;
    ~ObjServer() = delete;

    /**
     * @brief 
     * 
     * @param meshName 
     * @param objPath 
     */
    static void loadMesh(const std::string& meshName, const std::string& objPath);
    static void loadMeshFromSource(const std::string& meshName, const char* objSrc);

    /**
     * @brief Get the Mesh object
     * 
     * @param meshName 
     * @return Mesh* 
     */
    static Mesh* getMesh(const std::string& meshName);

    /**
     * @brief Removes a mesh from the mesh map
     * 
     * @param meshName 
     */
    static void removeMesh(const std::string& meshName);
    static void clear() { meshMap.clear(); }
};

} // namespace kerf