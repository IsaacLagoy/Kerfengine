#pragma once

#include <kerf/node/Node3d.h>
#include <kerf/render/material/AbstractModel.h>


namespace kerf {
    
// forward declarations
class Mesh;
class Material;
class Scene;
class Shader;

class Model3d : public Node3d, public AbstractModel {
    friend class Scene;

public:
    struct Params {
        glm::vec3 position = glm::vec3(0.0f);
        glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 scale = glm::vec3(1.0f);
        glm::vec4 color = glm::vec4(1.0f);
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;
    };

public:
    explicit Model3d();

    explicit Model3d(const Params& params);

    Model3d(
        const glm::vec3& position, 
        const glm::quat& rotation, 
        const glm::vec3& scale, 
        const glm::vec4& color,
        Mesh* mesh, 
        Material* material, 
        Shader* shader
    );
    
    ~Model3d() = default;

protected:
    virtual void draw(const glm::mat4& viewProjection) override;
};

} // namespace kerf