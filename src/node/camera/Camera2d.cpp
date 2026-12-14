#include <kerf/node/camera/Camera2d.h>


namespace kerf {

Camera2d::Camera2d(const Projection& projection) :
    Node2d({ .layer = projection.getFramingZ(1.0f) }),
    AbstractCamera(*this, projection)
{}

Camera2d::Camera2d(const Params& params, const Projection& projection) :
    Node2d(params),
    AbstractCamera(*this, projection)
{}

void Camera2d::exitScene(Scene* scene)
{
    leaveScene(scene);
}

} // namespace kerf
