#include <kerf/surface/CylinderSurface.h>
#include "surface/Span.h"


namespace kerf {

using namespace detail;

CylinderSurface::CylinderSurface(float radius, float height) :
    radius(radius),
    halfHeight(height * 0.5f)
{
    require(radius > 0.0f, "[CylinderSurface] radius has to be positive");
    require(height >= 0.0f, "[CylinderSurface] height cannot be negative");
}

std::optional<RayHit> CylinderSurface::raycastLocal(const Ray& ray) const
{
    return firstHit(ray, overlap(pipeSpan(ray, radius), slabSpan(ray, 1, -halfHeight, halfHeight)));
}

} // namespace kerf
