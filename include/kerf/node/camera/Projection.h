#pragma once

#include <glm/glm.hpp>

#include <memory>


namespace kerf {

// forward declaration
class Viewport;

/**
 * @brief How the world is flattened onto the image and how much of it fits
 */
class Projection {
private:
    float near;
    float far;

public:
    virtual ~Projection() = default;

    // cameras keep their own copy
    virtual std::unique_ptr<Projection> clone() const = 0;

    // throws if the viewport was never told which side to keep
    virtual glm::mat4 getMatrix(const Viewport& viewport) const = 0;

    // camera z that frames the z = 0 plane like an orthographic projection with this zoom
    virtual float getFramingZ(float zoom) const = 0;

    float getNear() const;
    float getFar() const;

protected:
    Projection(float near, float far);

    // only subclasses copy, so none is cut down to its base
    Projection(const Projection& other) = default;
    Projection& operator=(const Projection& other) = default;

    // extends half the view along the side the viewport keeps to both sides
    static glm::vec2 getHalfView(const Viewport& viewport, float keptHalf);
};

// everything keeps its size, no matter how far away it is
class OrthographicProjection : public Projection {
private:
    float zoom;

public:
    // the view is 2 / zoom along the side the viewport keeps
    explicit OrthographicProjection(float zoom, float near = -1000.0f, float far = 1000.0f);

    virtual std::unique_ptr<Projection> clone() const override;
    virtual glm::mat4 getMatrix(const Viewport& viewport) const override;

    // always 0, the framing does not depend on z
    virtual float getFramingZ(float zoom) const override;
};

// things get smaller with distance
class PerspectiveProjection : public Projection {
private:
    float fov;

public:
    // fov is in radians along the side the viewport keeps
    // throws unless 0 < fov < pi and 0 < near < far
    explicit PerspectiveProjection(float fov, float near = 0.01f, float far = 1000.0f);

    virtual std::unique_ptr<Projection> clone() const override;
    virtual glm::mat4 getMatrix(const Viewport& viewport) const override;
    virtual float getFramingZ(float zoom) const override;
};

} // namespace kerf
