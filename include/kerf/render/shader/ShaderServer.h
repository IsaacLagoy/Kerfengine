#pragma once

#include <kerf/render/shader/Shader.h>

#include <memory>
#include <string>
#include <unordered_map>


namespace kerf {

/**
 * @brief Global class used to load and service shaders
 * 
 * Stores all shaders as unique_ptrs and will clean up at program end.
 * 
 */
class ShaderServer {
private:
    // Stores all shaders for the program
    static std::unordered_map<std::string, std::unique_ptr<Shader>> shaderMap;

    // a taken name is replaced in place, so pointers to the old shader stay valid
    static void store(const std::string& shaderName, std::unique_ptr<Shader> shader);

public:
    // There should be no instances of this class, everything is static 
    ShaderServer() = delete;
    ~ShaderServer() = delete;

    /**
     * @brief Load a shader into the server from source. 
     * 
     * Creates a shader program using the source files through the shader constructor.
     * Adds the shader to the shader map, replacing one with the same name.
     * A shader that fails to compile leaves the old one in place.
     * 
     * @param shaderName key for accessing the shader in the server map
     * @param vertexShaderPath vertex shader file path, relative to the executable
     * @param fragmentShaderPath fragment shader file path, relative to the executable
     */
    static void loadShader(const std::string& shaderName, const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
    static void loadShaderFromSource(
        const std::string& shaderName,
        const char* vertexSrc,
        const char* fragmentSrc
    );

    /**
     * @brief Get a shader pointer from the shader map.
     * 
     * @param shaderName key for accessing the shader in the shader map. Defined on load.
     * @return Shader* 
     */
    static Shader* getShader(const std::string& shaderName);

    /**
     * @brief Removes a shader from the shader map.
     * 
     * @param shaderName key for accessing the shader in the shader map. Defined on load.
     */
    static void removeShader(const std::string& shaderName);
    static void clear() { shaderMap.clear(); }
};

} // namespace kerf