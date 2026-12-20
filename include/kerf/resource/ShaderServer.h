#pragma once

#include <kerf/render/material/Uniform.h>

#include <glad/glad.h>
#include <string>
#include <unordered_map>
#include <memory>
#include <span>


namespace kerf {

// ------------------------------------------------------------
// Shader class
// ------------------------------------------------------------

/**
 * @brief OpenGL shader program
 * 
 * Creates and stores an OpenGL vertex and fragment shader program.
 * 
 */
class Shader {
private:
    // Name of the shader, same as the key in the ShaderServer map
    std::string name;

    // ID of the vertex shader
    GLuint vShaderID = 0;

    // ID of the fragment shader
    GLuint fShaderID = 0;

    // ID of the linked program
    GLuint programID = 0;

    // program currently in use so repeat binds can be skipped
    static GLuint boundProgram;

    // trades every member, so the server can replace a shader at the same address
    void swap(Shader& other) noexcept;
    friend class ShaderServer;

public:
    /**
     * @brief Construct a new Shader object
     * 
     * @param name string key used in the ShaderServer map
     * @param vertexShaderPath vertex shader file path, relative to the executable
     * @param fragmentShaderPath fragment shader file path, relative to the executable
     */
    Shader(const std::string& name, const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
    Shader(
        const std::string& name,
        const char* vertexSrc,
        const char* fragmentSrc,
        const char* vertexLabel,
        const char* fragmentLabel
    );
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&&) = delete;
    Shader& operator=(Shader&&) = delete;

    /**
     * @brief Initializes the shader in OpenGL
     * 
     * @param vertexShaderPath vertex shader file path, relative to the executable
     * @param fragmentShaderPath fragment shader file path, relative to the executable
     */
    void init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);

    /**
     * @brief Compile and link GLSL already in memory.
     */
    void compile(
        const char* vertexSrc,
        const char* fragmentSrc,
        const char* vertexLabel,
        const char* fragmentLabel
    );

    /**
     * @brief Destroys the OpenGL shader
     * 
     */
    void destroy();

    /**
     * @brief Get the Program ID
     * 
     * @return GLuint 
     */
    GLuint getProgramID();

    /**
     * @brief Get the program location of the uniform
     * 
     * @param uniformName name of the uniform found in the program source
     * @return GLint, -1 when the program has no such uniform
     */
    GLint getUniformLocation(const std::string& uniformName);

    // binds the program then sets the uniform, skipping names the program lacks
    void setUniform(const std::string& name, const UniformType& value);

    // binds the program then fills a uniform array starting at index 0
    void setUniform(const std::string& name, std::span<const float> values);
    void setUniform(const std::string& name, std::span<const int32_t> values);
    void setUniform(const std::string& name, std::span<const glm::vec2> values);
    void setUniform(const std::string& name, std::span<const glm::vec3> values);
    void setUniform(const std::string& name, std::span<const glm::vec4> values);
    void setUniform(const std::string& name, std::span<const glm::mat4> values);

    /**
     * @brief Get the program location of the attribute
     * 
     * @param attributeName name of the attribute found in the program source
     * @return GLuint 
     */
    GLuint getAttributeLocation(const std::string& attributeName);

    /**
     * @brief Get the Name object
     * 
     * @return const std::string& 
     */
    const std::string& getName() const;

    /**
     * @brief Shorthand for glUseProgram(programID)
     * 
     */
    void bind();

    /**
     * @brief Shorthand for glUseProgram(0)
     * 
     */
    void unbind();
};

// ------------------------------------------------------------
// Shader Server class
// ------------------------------------------------------------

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