#pragma once

#include <kerf/node/Node3d.h>
#include <kerf/node/camera/AbstractCamera.h>


namespace kerf {

/**
 * @brief A camera that can be placed and turned freely
 */
class Camera3d : public Node3d, public AbstractCamera {
public:
    struct Params {
        // node 3d params
        glm::vec3 position = glm::vec3(0.0f);
        glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 scale = glm::vec3(1.0f);

        // required, only referenced here and copied by the camera
        const Projection& projection;
    };

public:
    // starts at the z that frames layer 0 like zoom 1
    explicit Camera3d(const Projection& projection);

    // placed exactly as given, see Projection::getFramingZ for the z of a perspective camera
    explicit Camera3d(const Params& params);

    virtual ~Camera3d() = default;

protected:
    virtual void exitScene(Scene* scene) override;
    virtual glm::mat3 getParentAxes() const override;
};

} // namespace kerf
