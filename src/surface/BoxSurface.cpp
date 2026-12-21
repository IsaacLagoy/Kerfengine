#include <kerf/surface/BoxSurface.h>
#include "surface/Span.h"


namespace kerf {

using namespace detail;

BoxSurface::BoxSurface(const glm::vec3& size) :
    half(size * 0.5f)
{
    require(size.x >= 0.0f && size.y >= 0.0f && size.z >= 0.0f, "[BoxSurface] size cannot be negative");
}

std::optional<RayHit> BoxSurface::raycastLocal(const Ray& ray) const
{
    return firstHit(ray, boxSpan(ray, -half, half));
}

} // namespace kerf
