#include <kerf/node/model/Model2d.h>


namespace kerf {

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Model2d::Model2d() : Model2d(Params{}) {}

Model2d::Model2d(const Params& params) :
    Node2d({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
    }),
    AbstractModel(params.mesh, params.material, params.shader)
{
    setColor(params.color);
}

Model2d::Model2d(
    const glm::vec2& position,
    float angle,
    const glm::vec2& scale,
    const glm::vec4& color,
    Mesh* mesh,
    Material* material,
    Shader* shader
) :
    Node2d(position, angle, scale),
    AbstractModel(mesh, material, shader)
{
    setColor(color);
}

void Model2d::draw(const glm::mat4& viewProjection)
{
    AbstractModel::draw(viewProjection, getModelMatrix());
    Node2d::draw(viewProjection);
}

} // namespace kerf
