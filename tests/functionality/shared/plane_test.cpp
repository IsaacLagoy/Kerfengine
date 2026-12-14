#include "Harness.h"

#include <kerf/shared/Structs.h>

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a plane from a normal")
{
    const glm::vec3 origin(1.0f, -2.0f, 3.0f);
    for (float length : { 1e-3f, 1.0f, 250.0f })
    {
        const Plane plane(origin, glm::vec3(2.0f, -1.0f, 2.0f) / 3.0f * length);
        CHECK(plane.origin == origin);
        CHECK(plane.normal == near(glm::vec3(2.0f, -1.0f, 2.0f) / 3.0f, 1e-6f));
    }

    CHECK_THROWS_AS(Plane(origin, glm::vec3(0.0f)), std::runtime_error);
}

TEST_CASE("a plane from three points")
{
    // ccw when seen from +z, swapping the points flips it
    const glm::vec3 origin(1.0f, -2.0f, 3.0f);
    const glm::vec3 a = origin + glm::vec3(4.0f, 0.0f, 0.0f);
    const glm::vec3 b = origin + glm::vec3(1.0f, 2.0f, 0.0f);
    CHECK(Plane(origin, a, b).origin == origin);
    CHECK(Plane(origin, a, b).normal == near(glm::vec3(0.0f, 0.0f, 1.0f), 1e-6f));
    CHECK(Plane(origin, b, a).normal == near(glm::vec3(0.0f, 0.0f, -1.0f), 1e-6f));

    // the size of the triangle does not matter
    for (float size : { 1e-5f, 1.0f, 1e4f })
    {
        const Plane plane(glm::vec3(0.0f), glm::vec3(size, 0.0f, -size), glm::vec3(0.0f, size, -size));
        CHECK(glm::length(plane.normal) == near(1.0f, 1e-6f));
        CHECK(plane.normal == near(glm::normalize(glm::vec3(1.0f)), 1e-6f));
    }
}

TEST_CASE("collinear points do not make a plane")
{
    const glm::vec3 origin(0.1f, 0.2f, 0.3f);
    const glm::vec3 direction(0.3f, -0.7f, 0.9f);
    for (float size : { 1e-2f, 1.0f, 1e3f })
    {
        CHECK_THROWS_AS(Plane(origin, origin + direction * size, origin + direction * size * 2.7f), std::runtime_error);
        CHECK_THROWS_AS(Plane(origin, origin + direction * size, origin - direction * size * 1.3f), std::runtime_error);
    }

    // points on top of each other
    const glm::vec3 other = origin + direction;
    CHECK_THROWS_AS(Plane(origin, origin, other), std::runtime_error);
    CHECK_THROWS_AS(Plane(origin, other, origin), std::runtime_error);
    CHECK_THROWS_AS(Plane(origin, other, other), std::runtime_error);
    CHECK_THROWS_AS(Plane(origin, origin, origin), std::runtime_error);
}
