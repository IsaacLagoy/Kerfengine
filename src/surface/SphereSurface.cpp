#include <kerf/surface/SphereSurface.h>
#include "surface/Span.h"


namespace kerf {

using namespace detail;

SphereSurface::SphereSurface(float radius) :
    radius(radius)
{
    require(radius > 0.0f, "[SphereSurface] radius has to be positive");
}

std::optional<RayHit> SphereSurface::raycastLocal(const Ray& ray) const
{
    return firstHit(ray, ballSpan(ray, radius));
}

} // namespace kerf
