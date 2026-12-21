#pragma once

#include <kerf/shared/Const.h>
#include <kerf/shared/Structs.h>
#include <glm/glm.hpp>
#include <optional>
#include <stdexcept>
#include <string>


namespace kerf::detail {

// ------------------------------------------------
// Spans, the part of a ray inside of a convex shape
// ------------------------------------------------

struct Span {
    float enter;
    float exit;
    glm::vec3 enterNormal = glm::vec3(0.0f);
    glm::vec3 exitNormal = glm::vec3(0.0f);
};

inline const Span EVERYWHERE = { -INFINITY_FLOAT, INFINITY_FLOAT };
inline const Span NOWHERE = { INFINITY_FLOAT, -INFINITY_FLOAT };

inline bool isEmpty(const Span& span)
{
    return !(span.enter <= span.exit);
}

// between two planes across an axis
inline Span slabSpan(const Ray& ray, glm::length_t axis, float low, float high)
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

inline Span ballSpan(const Ray& ray, float radius)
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
inline Span pipeSpan(const Ray& ray, float radius)
{
    const glm::vec3 flat(1.0f, 0.0f, 1.0f);
    return ballSpan({ ray.origin * flat, ray.direction * flat }, radius);
}

inline Span overlap(const Span& a, const Span& b)
{
    const Span& enter = a.enter > b.enter ? a : b;
    const Span& exit = a.exit < b.exit ? a : b;
    return { enter.enter, exit.exit, enter.enterNormal, exit.exitNormal };
}

// only for parts of one convex shape, the ray has no gap between those
inline Span join(const Span& a, const Span& b)
{
    if (isEmpty(a) || isEmpty(b))
    {
        return isEmpty(a) ? b : a;
    }
    const Span& enter = a.enter < b.enter ? a : b;
    const Span& exit = a.exit > b.exit ? a : b;
    return { enter.enter, exit.exit, enter.enterNormal, exit.exitNormal };
}

inline Span boxSpan(const Ray& ray, const glm::vec3& low, const glm::vec3& high)
{
    const Span x = slabSpan(ray, 0, low.x, high.x);
    const Span y = slabSpan(ray, 1, low.y, high.y);
    const Span z = slabSpan(ray, 2, low.z, high.z);
    return overlap(overlap(x, y), z);
}

// where the ray enters, or leaves if it starts inside
inline std::optional<RayHit> firstHit(const Ray& ray, const Span& span)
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

// for the sizes that surfaces are made with
inline void require(bool isValid, const std::string& message)
{
    if (!isValid)
    {
        throw std::invalid_argument(ANSI_RED + message + ANSI_RESET);
    }
}

} // namespace kerf::detail
