#include <kerf/node/Model3d.h>


namespace kerf {

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Model3d::Model3d() : Node3d() {}

Model3d::Model3d(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale, Mesh* mesh, Material* material, Shader* shader) :
    Node3d(position, rotation, scale),
    AbstractModel(mesh, material, shader)
{}

void Model3d::draw(const glm::mat4& viewProjection)
{
    AbstractModel::draw(viewProjection, getModelMatrix());
    Node3d::draw(viewProjection);
}

} // namespace kerf
