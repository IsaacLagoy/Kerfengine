#pragma once 

#include <kerf/engine/render/material/Uniform.h>

#include <glm/glm.hpp>
#include <unordered_map>
#include <string>
#include <optional>


namespace kerf {

// forward declarations
class Mesh;
class Material;
class Shader;

// ------------------------------------------------------------
// AbstractModel
// ------------------------------------------------------------

class AbstractModel {
private:
    Mesh* mesh = nullptr;
    Material* material = nullptr;
    Shader* shader = nullptr;
    glm::vec4 color = glm::vec4(1.0f);

    std::unordered_map<std::string, UniformType> uniforms;

public:
    AbstractModel();
    AbstractModel(Mesh* mesh, Material* material, Shader* shader);
    ~AbstractModel() = default;

    void draw(
        const glm::mat4& viewProjection,
        const glm::mat4& modelMatrix,
        std::optional<float> layer = std::nullopt
    );

    // uniforms
    void setUniform(const std::string& name, const UniformType& value);
    void removeUniform(const std::string& name);

    // getters
    Mesh* getMesh() const;
    Material* getMaterial() const;
    Shader* getShader() const;
    glm::vec4 getColor() const;
    const std::unordered_map<std::string, UniformType>& getUniforms() const;

    // setters
    void setMesh(Mesh* mesh);
    void setMaterial(Material* material);
    void setShader(Shader* shader);
    void setColor(const glm::vec4& color);
};

}; // namespace kerf