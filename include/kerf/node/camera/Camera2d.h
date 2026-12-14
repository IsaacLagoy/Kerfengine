#pragma once

#include <kerf/node/Node2d.h>
#include <kerf/node/camera/AbstractCamera.h>
#include <glm/glm.hpp>


namespace kerf {

/**
 * @brief A camera with the 2d interface, for scenes that are seen straight on
 *
 * radians roll the view and the layer is the distance a perspective projection needs
 */
class Camera2d : public Node2d, public AbstractCamera {
public:
    struct Params {
        // node 2d params
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;

        // required, only referenced here and copied by the camera
        const Projection& projection;
    };

public:
    // starts on the layer that frames layer 0 like zoom 1
    explicit Camera2d(const Projection& projection);

    // placed exactly as given, see Projection::getFramingZ for the layer of a perspective camera
    explicit Camera2d(const Params& params);

    virtual ~Camera2d() = default;

protected:
    virtual void exitScene(Scene* scene) override;
    virtual glm::mat3 getParentAxes() const override;
};

} // namespace kerf
