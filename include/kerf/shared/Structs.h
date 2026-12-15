#pragma once

#include <kerf/shared/Const.h>
#include <glm/gtc/constants.hpp>
#include <glm/glm.hpp>
#include <stdexcept>


namespace kerf {

struct Face {
    glm::vec2 v1;
    glm::vec2 v2;
    glm::vec2 v3;
};

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};

// where a ray meets something
struct RayHit {
    // position = origin + direction * distance
    float distance;
    glm::vec3 position;

    // unit length
    glm::vec3 normal;
};

struct Plane {
    glm::vec3 origin;

    // unit length
    glm::vec3 normal;

    Plane(const glm::vec3& origin, const glm::vec3& normal) :
        origin(origin)
    {
        const float length = glm::length(normal);
        if (length < glm::epsilon<float>())
        {
            throw std::runtime_error(ANSI_RED + "[Plane] normal cannot be 0 vector" + ANSI_RESET);
        }

        this->normal = normal / length;
    }

    // the normal faces the side where origin, a, b are ccw
    Plane(const glm::vec3& origin, const glm::vec3& a, const glm::vec3& b) :
        origin(origin)
    {
        const glm::vec3 toA = a - origin;
        const glm::vec3 toB = b - origin;
        const glm::vec3 perpendicular = glm::cross(toA, toB);
        const float length = glm::length(perpendicular);

        // relative to the edges so that small triangles are still valid
        constexpr float MIN_SINE = 1e-5f;
        if (length <= MIN_SINE * glm::length(toA) * glm::length(toB))
        {
            throw std::runtime_error(ANSI_RED + "[Plane] points cannot be collinear" + ANSI_RESET);
        }

        normal = perpendicular / length;
    }
};

} // namespace kerf
