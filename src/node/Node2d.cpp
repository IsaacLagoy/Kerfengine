#include <kerf/node/Node2d.h>
#include <kerf/shared/Math.h>


namespace kerf {

namespace {

const glm::vec3 kZAxis(0.0f, 0.0f, 1.0f);

// direction of the rotated x axis in the xy plane
float angleAroundZ(const glm::quat& rotation)
{
    const glm::vec3 x = rotation * glm::vec3(1.0f, 0.0f, 0.0f);
    return glm::atan(x.y, x.x);
}

} // namespace

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Node2d::Node2d() : Node2d(Params{}) {}

Node2d::Node2d(const glm::vec2& position, float radians, const glm::vec2& scale) :
    Node3d(glm::vec3(position, 0.0f), glm::angleAxis(radians, kZAxis), glm::vec3(scale, 1.0f))
{}

Node2d::Node2d(const Params& params) :
    Node3d(glm::vec3(params.position, params.layer), glm::angleAxis(params.radians, kZAxis), glm::vec3(params.scale, 1.0f))
{}

Node2d::~Node2d()
{
    // no op
}

// ------------------------------------------------------------
// Setters
// ------------------------------------------------------------

void Node2d::setPosition(const glm::vec2& position)
{
    setPosition(glm::vec3(position, getZ()));
}

void Node2d::setRadians(float radians)
{
    setRotation(glm::angleAxis(radians, kZAxis));
}

void Node2d::setScale(const glm::vec2& scale)
{
    setScale(glm::vec3(scale, getScale().z));
}

void Node2d::setWorldPosition(const glm::vec2& worldPosition)
{
    const glm::mat4 parent = getParentModelMatrix();
    const glm::mat2 axes(parent);
    if (glm::determinant(axes) == 0.0f)
    {
        return;
    }

    // world position of this layer's origin, a tilted parent shifts it
    const glm::vec2 origin(parent * glm::vec4(0.0f, 0.0f, getZ(), 1.0f));
    setPosition(glm::inverse(axes) * (worldPosition - origin));
}

void Node2d::setLayer(float layer)
{
    setZ(layer);
}

void Node2d::lookat2d(const glm::vec2& target, float angle)
{
    const glm::mat2 axes(getParentAxes());
    if (glm::determinant(axes) == 0.0f)
    {
        return;
    }

    // solve in the parent's space, where this node only rotates
    const glm::vec2 toTarget = glm::inverse(axes) * (target - glm::vec2(getWorldPosition()));
    if (!hasDirection(toTarget))
    {
        return;
    }

    setRadians(glm::atan(toTarget.y, toTarget.x) - angle);
}

// ------------------------------------------------------------
// Getters
// ------------------------------------------------------------

float Node2d::getLayer() const
{
    return getZ();
}

float Node2d::getRadians() const
{
    return angleAroundZ(getRotation());
}

float Node2d::getWorldRadians() const
{
    return angleAroundZ(getWorldRotation());
}

} // namespace kerf
