#include <kerf/node/model/Model3d.h>


namespace kerf {

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Model3d::Model3d() : Model3d(Params{}) {}

Model3d::Model3d(const Params& params) :
    Node3d({
        .position = params.position,
        .rotation = params.rotation,
        .scale = params.scale,
    }),
    AbstractModel(params.mesh, params.material, params.shader)
{
    setColor(params.color);
}

Model3d::Model3d(
    const glm::vec3& position,
    const glm::quat& rotation,
    const glm::vec3& scale,
    const glm::vec4& color,
    Mesh* mesh,
    Material* material,
    Shader* shader
) :
    Node3d(position, rotation, scale),
    AbstractModel(mesh, material, shader)
{
    setColor(color);
}

void Model3d::draw(const glm::mat4& viewProjection)
{
    AbstractModel::draw(viewProjection, getModelMatrix());
    Node3d::draw(viewProjection);
}

} // namespace kerf
