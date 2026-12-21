#include <kerf/surface/MeshSurface.h>
#include <kerf/geometry/MeshGeometry.h>
#include <kerf/shared/Const.h>
#include "surface/Span.h"
#include <vector>


namespace kerf {

using namespace detail;

namespace {

// twice the signed area of the triangle between a, b and the origin
// products of two floats are exact in double, so triangles that share an edge always agree on its side
double signedArea(const glm::dvec2& a, const glm::dvec2& b)
{
    return a.x * b.y - a.y * b.x;
}

} // namespace

MeshSurface::MeshSurface(const std::shared_ptr<const MeshGeometry>& geometry) :
    geometry(geometry)
{
    require(geometry != nullptr, "[MeshSurface] geometry cannot be null");
}

std::optional<RayHit> MeshSurface::raycastLocal(const Ray& ray) const
{
    const Span bounds = boxSpan(ray, geometry->getLow(), geometry->getHigh());
    if (isEmpty(bounds) || bounds.exit < 0.0f)
    {
        return std::nullopt;
    }

    // the longest axis of the direction, and the other two
    const glm::vec3 size = glm::abs(ray.direction);
    const glm::length_t z = size.x > size.y ? (size.x > size.z ? 0 : 2) : (size.y > size.z ? 1 : 2);
    const glm::length_t x = (z + 1) % 3;
    const glm::length_t y = (z + 2) % 3;

    float nearest = INFINITY_FLOAT;
    glm::uvec3 nearestFace(0);
    const std::vector<glm::vec3>& vertices = geometry->getVertices();
    for (const glm::uvec3& face : geometry->getFaces())
    {
        // slide the corners along the ray until they are level with its origin, then it is a 2d test
        glm::dvec2 corners[3];
        double depths[3];
        for (glm::length_t k = 0; k < 3; ++k)
        {
            const glm::vec3 corner = vertices[face[k]] - ray.origin;
            const float depth = corner[z] / ray.direction[z];
            corners[k] = glm::dvec2(corner[x] - ray.direction[x] * depth, corner[y] - ray.direction[y] * depth);
            depths[k] = depth;
        }

        // the ray is inside if it is on the same side of every edge
        const double a = signedArea(corners[1], corners[2]);
        const double b = signedArea(corners[2], corners[0]);
        const double c = signedArea(corners[0], corners[1]);
        const bool isInside = (a >= 0.0 && b >= 0.0 && c >= 0.0) || (a <= 0.0 && b <= 0.0 && c <= 0.0);
        const double area = a + b + c;
        if (!isInside || area == 0.0)
        {
            continue;
        }

        const float distance = static_cast<float>((a * depths[0] + b * depths[1] + c * depths[2]) / area);
        if (distance >= 0.0f && distance < nearest)
        {
            nearest = distance;
            nearestFace = face;
        }
    }

    if (nearest == INFINITY_FLOAT)
    {
        return std::nullopt;
    }

    const glm::vec3& corner = vertices[nearestFace.x];
    return RayHit{
        .distance = nearest,
        .position = ray.origin + ray.direction * nearest,
        .normal = glm::cross(vertices[nearestFace.y] - corner, vertices[nearestFace.z] - corner)
    };
}

} // namespace kerf
