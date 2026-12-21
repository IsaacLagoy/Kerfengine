#include <kerf/surface/Surface.h>


namespace kerf {

namespace {

// volume of the axes relative to their lengths, flatter than this cannot be inverted
constexpr float MIN_VOLUME = 1e-6f;

} // namespace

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

} // namespace kerf
