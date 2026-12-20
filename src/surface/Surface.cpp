#include <kerf/surface/Surface.h>
#include <kerf/geometry/MeshGeometry.h>
#include <kerf/shared/Const.h>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>


namespace kerf {

namespace {

// volume of the axes relative to their lengths, flatter than this cannot be inverted
constexpr float MIN_VOLUME = 1e-6f;

// ------------------------------------------------
// Spans, the part of a ray inside of a convex shape
// ------------------------------------------------

struct Span {
    float enter;
    float exit;
    glm::vec3 enterNormal = glm::vec3(0.0f);
    glm::vec3 exitNormal = glm::vec3(0.0f);
};

const Span EVERYWHERE = { -INFINITY_FLOAT, INFINITY_FLOAT };
const Span NOWHERE = { INFINITY_FLOAT, -INFINITY_FLOAT };

bool isEmpty(const Span& span)
{
    return !(span.enter <= span.exit);
}

// between two planes across an axis
Span slabSpan(const Ray& ray, glm::length_t axis, float low, float high)
{
    const float origin = ray.origin[axis];
    const float direction = ray.direction[axis];
    if (direction == 0.0f)
    {
        return origin >= low && origin <= high ? EVERYWHERE : NOWHERE;
    }

    const float toLow = (low - origin) / direction;
    const float toHigh = (high - origin) / direction;
    glm::vec3 normal(0.0f);
    normal[axis] = direction > 0.0f ? 1.0f : -1.0f;
    return { glm::min(toLow, toHigh), glm::max(toLow, toHigh), -normal, normal };
}

Span ballSpan(const Ray& ray, float radius)
{
    const float lengthSquared = glm::dot(ray.direction, ray.direction);
    if (lengthSquared == 0.0f)
    {
        return glm::dot(ray.origin, ray.origin) <= radius * radius ? EVERYWHERE : NOWHERE;
    }

    // measured from the closest point, the quadratic formula loses small radii when the origin is far away
    const float closest = -glm::dot(ray.origin, ray.direction) / lengthSquared;
    const glm::vec3 offset = ray.origin + ray.direction * closest;
    const float remaining = radius * radius - glm::dot(offset, offset);
    if (!(remaining >= 0.0f))
    {
        return NOWHERE;
    }

    const float half = glm::sqrt(remaining / lengthSquared);
    const glm::vec3 chord = ray.direction * half;
    return { closest - half, closest + half, offset - chord, offset + chord };
}

// endless along y, the same as a ball that ignores y
Span pipeSpan(const Ray& ray, float radius)
{
    const glm::vec3 flat(1.0f, 0.0f, 1.0f);
    return ballSpan({ ray.origin * flat, ray.direction * flat }, radius);
}

Span overlap(const Span& a, const Span& b)
{
    const Span& enter = a.enter > b.enter ? a : b;
    const Span& exit = a.exit < b.exit ? a : b;
    return { enter.enter, exit.exit, enter.enterNormal, exit.exitNormal };
}

// only for parts of one convex shape, the ray has no gap between those
Span join(const Span& a, const Span& b)
{
    if (isEmpty(a) || isEmpty(b))
    {
        return isEmpty(a) ? b : a;
    }
    const Span& enter = a.enter < b.enter ? a : b;
    const Span& exit = a.exit > b.exit ? a : b;
    return { enter.enter, exit.exit, enter.enterNormal, exit.exitNormal };
}

Span boxSpan(const Ray& ray, const glm::vec3& low, const glm::vec3& high)
{
    const Span x = slabSpan(ray, 0, low.x, high.x);
    const Span y = slabSpan(ray, 1, low.y, high.y);
    const Span z = slabSpan(ray, 2, low.z, high.z);
    return overlap(overlap(x, y), z);
}

// where the ray enters, or leaves if it starts inside
std::optional<RayHit> firstHit(const Ray& ray, const Span& span)
{
    if (isEmpty(span) || span.exit < 0.0f)
    {
        return std::nullopt;
    }

    const bool isOutside = span.enter >= 0.0f;
    const float distance = isOutside ? span.enter : span.exit;
    return RayHit{
        .distance = distance,
        .position = ray.origin + ray.direction * distance,
        .normal = isOutside ? span.enterNormal : span.exitNormal
    };
}

// ------------------------------------------------
// Helpers
// ------------------------------------------------

// twice the signed area of the triangle between a, b and the origin
// products of two floats are exact in double, so triangles that share an edge always agree on its side
double signedArea(const glm::dvec2& a, const glm::dvec2& b)
{
    return a.x * b.y - a.y * b.x;
}

void require(bool isValid, const std::string& message)
{
    if (!isValid)
    {
        throw std::invalid_argument(ANSI_RED + message + ANSI_RESET);
    }
}

} // namespace

// ------------------------------------------------
// Surface
// ------------------------------------------------

std::optional<RayHit> Surface::raycast(const Ray& ray, const glm::mat4& modelMatrix) const
{
    const glm::mat3 axes(modelMatrix);
    const float lengths = glm::length(axes[0]) * glm::length(axes[1]) * glm::length(axes[2]);
    if (!(glm::abs(glm::determinant(axes)) > MIN_VOLUME * lengths))
    {
        return std::nullopt;
    }

    // the direction is not normalized, so distances are the same in both spaces
    const glm::mat4 toLocal = glm::inverse(modelMatrix);
    const Ray local = {
        .origin = glm::vec3(toLocal * glm::vec4(ray.origin, 1.0f)),
        .direction = glm::mat3(toLocal) * ray.direction
    };
    if (local.direction == glm::vec3(0.0f))
    {
        return std::nullopt;
    }

    std::optional<RayHit> hit = raycastLocal(local);
    if (hit)
    {
        // the inverse transpose keeps normals perpendicular under uneven scale
        hit->position = ray.origin + ray.direction * hit->distance;
        hit->normal = glm::normalize(glm::transpose(glm::mat3(toLocal)) * hit->normal);
    }
    return hit;
}

// ------------------------------------------------
// BoxSurface
// ------------------------------------------------

BoxSurface::BoxSurface(const glm::vec3& size) :
    half(size * 0.5f)
{
    require(size.x >= 0.0f && size.y >= 0.0f && size.z >= 0.0f, "[BoxSurface] size cannot be negative");
}

std::optional<RayHit> BoxSurface::raycastLocal(const Ray& ray) const
{
    return firstHit(ray, boxSpan(ray, -half, half));
}

// ------------------------------------------------
// SphereSurface
// ------------------------------------------------

SphereSurface::SphereSurface(float radius) :
    radius(radius)
{
    require(radius > 0.0f, "[SphereSurface] radius has to be positive");
}

std::optional<RayHit> SphereSurface::raycastLocal(const Ray& ray) const
{
    return firstHit(ray, ballSpan(ray, radius));
}

// ------------------------------------------------
// CapsuleSurface
// ------------------------------------------------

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

// ------------------------------------------------
// CylinderSurface
// ------------------------------------------------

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

// ------------------------------------------------
// MeshSurface
// ------------------------------------------------

MeshSurface::MeshSurface(const MeshGeometry* geometry) :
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
    std::size_t nearestTriangle = 0;
    const std::vector<glm::vec3>& vertices = geometry->getVertices();
    for (std::size_t i = 0; i < vertices.size(); i += 3)
    {
        // slide the corners along the ray until they are level with its origin, then it is a 2d test
        glm::dvec2 corners[3];
        double depths[3];
        for (std::size_t k = 0; k < 3; ++k)
        {
            const glm::vec3 corner = vertices[i + k] - ray.origin;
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
            nearestTriangle = i;
        }
    }

    if (nearest == INFINITY_FLOAT)
    {
        return std::nullopt;
    }

    const glm::vec3& corner = vertices[nearestTriangle];
    return RayHit{
        .distance = nearest,
        .position = ray.origin + ray.direction * nearest,
        .normal = glm::cross(vertices[nearestTriangle + 1] - corner, vertices[nearestTriangle + 2] - corner)
    };
}

} // namespace kerf
