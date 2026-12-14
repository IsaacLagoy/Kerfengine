#include <kerf/render/camera/Projection.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/shared/Const.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

namespace kerf {

// ------------------------------------------------
// Projection
// ------------------------------------------------

Projection::Projection(float near, float far) :
    near(near),
    far(far)
{}

float Projection::getNear() const
{
    return near;
}

float Projection::getFar() const
{
    return far;
}

glm::vec2 Projection::getHalfView(const Viewport& viewport, float keptHalf)
{
    switch (viewport.getKeepDim())
    {
        case Viewport::KeepDim::Width: return glm::vec2(keptHalf, keptHalf / viewport.getAspect());
        case Viewport::KeepDim::Height: return glm::vec2(keptHalf * viewport.getAspect(), keptHalf);
        case Viewport::KeepDim::Invalid: break;
    }
    throw std::runtime_error(ANSI_RED + "[Projection] the viewport has no KeepDim, set it with setSize" + ANSI_RESET);
}

// ------------------------------------------------
// OrthographicProjection
// ------------------------------------------------

OrthographicProjection::OrthographicProjection(float zoom, float near, float far) :
    Projection(near, far),
    zoom(zoom)
{}

std::unique_ptr<Projection> OrthographicProjection::clone() const
{
    return std::make_unique<OrthographicProjection>(*this);
}

glm::mat4 OrthographicProjection::getMatrix(const Viewport& viewport) const
{
    const glm::vec2 half = getHalfView(viewport, 1.0f / zoom);
    return glm::ortho(-half.x, half.x, -half.y, half.y, getNear(), getFar());
}

float OrthographicProjection::getFramingZ(float zoom) const
{
    (void) zoom;
    return 0.0f;
}

// ------------------------------------------------
// PerspectiveProjection
// ------------------------------------------------

PerspectiveProjection::PerspectiveProjection(float fov, float near, float far) :
    Projection(near, far),
    fov(fov)
{
    // degrees and orthographic clip ranges would silently give a broken image
    if (!(fov > 0.0f && fov < glm::pi<float>()))
    {
        throw std::invalid_argument(ANSI_RED + "[PerspectiveProjection] fov has to be between 0 and pi radians" + ANSI_RESET);
    }
    if (!(near > 0.0f && far > near))
    {
        throw std::invalid_argument(ANSI_RED + "[PerspectiveProjection] needs 0 < near < far" + ANSI_RESET);
    }
}

std::unique_ptr<Projection> PerspectiveProjection::clone() const
{
    return std::make_unique<PerspectiveProjection>(*this);
}

glm::mat4 PerspectiveProjection::getMatrix(const Viewport& viewport) const
{
    // frustum takes the size on the near plane
    const glm::vec2 half = getHalfView(viewport, glm::tan(fov * 0.5f) * getNear());
    return glm::frustum(-half.x, half.x, -half.y, half.y, getNear(), getFar());
}

float PerspectiveProjection::getFramingZ(float zoom) const
{
    return 1.0f / (zoom * glm::tan(fov * 0.5f));
}

} // namespace kerf
