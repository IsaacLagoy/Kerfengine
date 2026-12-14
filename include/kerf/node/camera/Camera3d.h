#pragma once

#include <kerf/node/Node3d.h>
#include <kerf/node/camera/AbstractCamera.h>


namespace kerf {

/**
 * @brief A camera that can be placed and turned freely
 */
class Camera3d : public Node3d, public AbstractCamera {
public:
    // starts at the z that frames layer 0 like zoom 1
    explicit Camera3d(const Projection& projection);

    // placed exactly as given, see Projection::getFramingZ for the z of a perspective camera
    Camera3d(const Params& params, const Projection& projection);

    virtual ~Camera3d() = default;

protected:
    virtual void exitScene(Scene* scene) override;
};

} // namespace kerf
