#include <kerf/node/Model2d.h>


namespace kerf {

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Model2d::Model2d() : Node2d() {}

Model2d::Model2d(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader) :
    Node2d(position, angle, scale),
    AbstractModel(mesh, material, shader)
{}

void Model2d::draw(const glm::mat4& viewProjection)
{
    AbstractModel::draw(viewProjection, getModelMatrix());
    Node2d::draw(viewProjection);
}

} // namespace kerf
