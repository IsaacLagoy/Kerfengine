#pragma once

#include <kerf/shared/Structs.h>
#include <glm/glm.hpp>
#include <optional>


namespace kerf {

// forward declaration
class MeshGeometry;

/**
 * @brief A shape that rays can hit, centered on its own origin
 *
 * does not know where it is, the model matrix of a node places it
 */
class Surface {
public:
    virtual ~Surface() = default;

    // the closest hit in front of the ray, a ray that starts inside hits the far side
    // works with any scale and shear, but a node scaled to zero is never hit
    std::optional<RayHit> raycast(const Ray& ray, const glm::mat4& modelMatrix) const;

protected:
    Surface() = default;

    // only subclasses copy, so none is cut down to its base
    Surface(const Surface& other) = default;
    Surface& operator=(const Surface& other) = default;

private:
    // the direction is not unit length but never zero, the normal does not have to be unit length
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const = 0;
};

class BoxSurface : public Surface {
private:
    glm::vec3 half;

public:
    // full size, zero depth makes a flat card
    explicit BoxSurface(const glm::vec3& size);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

class SphereSurface : public Surface {
private:
    float radius;

public:
    explicit SphereSurface(float radius);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

// stands along y
class CapsuleSurface : public Surface {
private:
    float radius;

    // from the center to the middle of either round end
    float halfSegment;

public:
    // the height includes the round ends, so it is at least twice the radius
    explicit CapsuleSurface(float radius, float height);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

// stands along y and has closed ends
class CylinderSurface : public Surface {
private:
    float radius;
    float halfHeight;

public:
    // zero height makes a flat disc
    explicit CylinderSurface(float radius, float height);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

// triangles are hit from both sides, their normal is on the side where they are ccw
class MeshSurface : public Surface {
private:
    // owned by the MeshGeometryServer, never null
    const MeshGeometry* geometry;

public:
    // the geometry has to stay in the server for as long as it is used here
    explicit MeshSurface(const MeshGeometry* geometry);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
