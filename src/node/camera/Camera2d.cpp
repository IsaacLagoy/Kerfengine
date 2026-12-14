#include <kerf/node/camera/Camera2d.h>


namespace kerf {

Camera2d::Camera2d(const Projection& projection) :
    Node2d({ .layer = projection.getFramingZ(1.0f) }),
    AbstractCamera(*this, projection)
{}

Camera2d::Camera2d(const Params& params) :
    Node2d({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
    }),
    AbstractCamera(*this, params.projection)
{}

void Camera2d::exitScene(Scene* scene)
{
    leaveScene(scene);
}

glm::mat3 Camera2d::getParentAxes() const
{
    return glm::mat3_cast(getParentRotation());
}

} // namespace kerf
