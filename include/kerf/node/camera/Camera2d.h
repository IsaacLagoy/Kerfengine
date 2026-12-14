#pragma once

#include <kerf/node/Node2d.h>
#include <kerf/node/camera/AbstractCamera.h>


namespace kerf {

/**
 * @brief A camera with the 2d interface, for scenes that are seen straight on
 *
 * radians roll the view and the layer is the distance a perspective projection needs
 */
class Camera2d : public Node2d, public AbstractCamera {
public:
    // starts on the layer that frames layer 0 like zoom 1
    explicit Camera2d(const Projection& projection);

    // placed exactly as given, see Projection::getFramingZ for the layer of a perspective camera
    Camera2d(const Params& params, const Projection& projection);

    virtual ~Camera2d() = default;

protected:
    virtual void exitScene(Scene* scene) override;
};

} // namespace kerf
