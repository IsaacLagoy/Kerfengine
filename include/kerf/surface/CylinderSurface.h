#pragma once

#include <kerf/surface/Surface.h>


namespace kerf {

// stands along y and has closed ends
class CylinderSurface : public Surface {
private:
    float radius;
    float halfHeight;

public:
    // zero height makes a flat disc
    explicit CylinderSurface(float radius, float height);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
