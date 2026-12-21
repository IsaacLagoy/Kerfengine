#pragma once

#include <kerf/surface/Surface.h>


namespace kerf {

class SphereSurface : public Surface {
private:
    float radius;

public:
    explicit SphereSurface(float radius);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
