#include <kerf/node/camera/Camera3d.h>


namespace kerf {

Camera3d::Camera3d(const Projection& projection) :
    Node3d({ .position = glm::vec3(0.0f, 0.0f, projection.getFramingZ(1.0f)) }),
    AbstractCamera(*this, projection)
{}

Camera3d::Camera3d(const Params& params) :
    Node3d({
        .position = params.position,
        .rotation = params.rotation,
        .scale = params.scale,
    }),
    AbstractCamera(*this, params.projection)
{}

void Camera3d::exitScene(Scene* scene)
{
    leaveScene(scene);
}

glm::mat3 Camera3d::getParentAxes() const
{
    return glm::mat3_cast(getParentRotation());
}

} // namespace kerf
