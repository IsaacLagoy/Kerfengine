#pragma once

#include <kerf/node/Node2d.h>
#include <kerf/render/material/AbstractModel.h>
#include <glm/glm.hpp>


namespace kerf {

// forward declarations
class Mesh;
class Scene;
class Material;
class Shader;

class Model2d : public Node2d, public AbstractModel {
    friend class Scene;

public:
    struct Params {
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;
        glm::vec4 color = glm::vec4(1.0f);
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;
    };

public:
    explicit Model2d();

    explicit Model2d(const Params& params);

    Model2d(
        const glm::vec2& position, 
        float angle, 
        const glm::vec2& scale, 
        const glm::vec4& color,
        Mesh* mesh, 
        Material* material, 
        Shader* shader
    );
    
    ~Model2d() = default;

protected:
    virtual void draw(const glm::mat4& viewProjection) override;
};

} // namespace kerf