#include <kerf/node/Node3d.h>
#include <glm/gtc/matrix_transform.hpp>


namespace kerf {

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Node3d::Node3d(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale) :
    position(position),
    rotation(rotation),
    scale(scale)
{
    updateModelMatrix();
}

Node3d::~Node3d()
{
    // no op
}

// ------------------------------------------------------------
// Setters
// ------------------------------------------------------------

void Node3d::setPosition(const glm::vec3& position)
{
    this->position = position;
    updateModelMatrix();
}

void Node3d::setRotation(const glm::quat& rotation)
{
    this->rotation = rotation;
    updateModelMatrix();
}

void Node3d::setScale(const glm::vec3& scale)
{
    this->scale = scale;
    updateModelMatrix();
}

// ------------------------------------------------------------
// Getters
// ------------------------------------------------------------

glm::vec3 Node3d::getPosition() const
{
    return position;
}

glm::quat Node3d::getRotation() const
{
    return rotation;
}

glm::vec3 Node3d::getScale() const
{
    return scale;
}

glm::vec3 Node3d::getWorldPosition() const
{
    return glm::vec3(getModelMatrix()[3]);
}

glm::quat Node3d::getWorldRotation() const
{
    // leave out this node's scale, so a negative scale does not affect the rotation
    glm::mat3 axes = glm::mat3(getParentModelMatrix()) * glm::mat3_cast(rotation);

    // a mirrored basis is not a rotation, getWorldScale carries the flip instead
    if (glm::determinant(axes) < 0.0f)
    {
        axes[0] = -axes[0];
    }

    return glm::quat_cast(glm::mat3(
        glm::normalize(axes[0]),
        glm::normalize(axes[1]),
        glm::normalize(axes[2])
    ));
}

glm::vec3 Node3d::getWorldScale() const
{
    const glm::mat4& model = getModelMatrix();
    const bool parentMirrored = glm::determinant(glm::mat3(getParentModelMatrix())) < 0.0f;
    const float signX = (scale.x < 0.0f) != parentMirrored ? -1.0f : 1.0f;
    const float signY = scale.y < 0.0f ? -1.0f : 1.0f;
    const float signZ = scale.z < 0.0f ? -1.0f : 1.0f;
    return glm::vec3(
        signX * glm::length(glm::vec3(model[0])),
        signY * glm::length(glm::vec3(model[1])),
        signZ * glm::length(glm::vec3(model[2]))
    );
}

// ------------------------------------------------------------
// Model Matrix
// ------------------------------------------------------------

glm::mat4 Node3d::computeModelMatrix(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale)
{
    const glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation);
    return glm::scale(modelMatrix, scale);
}

void Node3d::updateModelMatrix()
{
    setLocalModelMatrix(computeModelMatrix(position, rotation, scale));
}

} // namespace kerf