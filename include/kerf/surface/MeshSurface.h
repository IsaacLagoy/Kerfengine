#pragma once

#include <kerf/surface/Surface.h>
#include <memory>


namespace kerf {

// forward declaration
class MeshGeometry;

// triangles are hit from both sides, their normal is on the side where they are ccw
class MeshSurface : public Surface {
private:
    // shared with the MeshGeometryServer, never null
    std::shared_ptr<const MeshGeometry> geometry;

public:
    explicit MeshSurface(const std::shared_ptr<const MeshGeometry>& geometry);

private:
    virtual std::optional<RayHit> raycastLocal(const Ray& ray) const override;
};

} // namespace kerf
