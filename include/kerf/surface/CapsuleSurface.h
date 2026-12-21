#pragma once

#include <kerf/surface/Surface.h>


namespace kerf {

// stands along y
class CapsuleSurface : public Surface {
private:
    float radius;

    // from the center to the middle of either round end
    float halfSegment;

public:
    // the height includes the round ends, so it is at least twice the radius
    explicit CapsuleSurface(float radius, float height);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
