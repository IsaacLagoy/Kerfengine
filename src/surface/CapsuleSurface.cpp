#include <kerf/surface/CapsuleSurface.h>
#include "surface/Span.h"


namespace kerf {

using namespace detail;

CapsuleSurface::CapsuleSurface(float radius, float height) :
    radius(radius),
    halfSegment(height * 0.5f - radius)
{
    require(radius > 0.0f, "[CapsuleSurface] radius has to be positive");
    require(height >= 2.0f * radius, "[CapsuleSurface] height includes the round ends, it has to be at least twice the radius");
}

std::optional<RayHit> CapsuleSurface::raycastLocal(const Ray& ray) const
{
    const glm::vec3 end(0.0f, halfSegment, 0.0f);
    const Span body = overlap(pipeSpan(ray, radius), slabSpan(ray, 1, -halfSegment, halfSegment));
    const Span top = ballSpan({ ray.origin - end, ray.direction }, radius);
    const Span bottom = ballSpan({ ray.origin + end, ray.direction }, radius);

    std::optional<RayHit> hit = firstHit(ray, join(join(body, top), bottom));
    if (hit)
    {
        // away from the segment, right on the seam the span can have the normal of the flat end of the body
        const float y = glm::clamp(hit->position.y, -halfSegment, halfSegment);
        hit->normal = hit->position - glm::vec3(0.0f, y, 0.0f);
    }
    return hit;
}

} // namespace kerf
