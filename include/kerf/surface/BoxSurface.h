#pragma once

#include <kerf/surface/Surface.h>
#include <glm/glm.hpp>


namespace kerf {

class BoxSurface : public Surface {
private:
    glm::vec3 half;

public:
    // full size, zero depth makes a flat card
    explicit BoxSurface(const glm::vec3& size);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
