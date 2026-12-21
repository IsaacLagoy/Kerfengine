#pragma once

#include <kerf/shared/Structs.h>
#include <glm/glm.hpp>
#include <optional>


namespace kerf {

/**
 * @brief A shape that rays can hit, centered on its own origin
 *
 * does not know where it is, the model matrix of a node places it
 */
class Surface {
public:
    virtual ~Surface() = default;

    // the closest hit in front of the ray, a ray that starts inside hits the far side
    // works with any scale and shear, but a node scaled to zero is never hit
    std::optional<RayHit> raycast(const Ray& ray, const glm::mat4& modelMatrix) const;

protected:
    Surface() = default;

    // only subclasses copy, so none is cut down to its base
    Surface(const Surface& other) = default;
    Surface& operator=(const Surface& other) = default;

private:
    // the direction is not unit length but never zero, the normal does not have to be unit length
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const = 0;
};

} // namespace kerf
