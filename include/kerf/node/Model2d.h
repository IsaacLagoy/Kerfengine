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
    Model2d(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader);
    ~Model2d() = default;

protected:
    // protected constructor for scene sentinel nodes
    Model2d();

    virtual void draw(const glm::mat4& viewProjection) override;
};

} // namespace kerf