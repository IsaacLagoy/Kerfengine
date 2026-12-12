#include <kerf/node/Node2d.h>
#include <glm/gtc/matrix_transform.hpp>


namespace kerf {
    
// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Node2d::Node2d(const glm::vec3& pose, const glm::vec2& scale) : pose(pose), scale(scale)
{
    updateModelMatrix();
}

Node2d::~Node2d()
{
    // no op
}

// ------------------------------------------------------------
// Setters
// ------------------------------------------------------------

void Node2d::setPose(const glm::vec3& pose)
{
    this->pose = pose;
    updateModelMatrix();
}

void Node2d::setScale(const glm::vec2& scale)
{
    this->scale = scale;
    updateModelMatrix();
}

void Node2d::setWorldPosition(const glm::vec2& worldPosition)
{
    const glm::mat4 parent = getParentModelMatrix();
    if (glm::determinant(parent) == 0.0f)
    {
        return;
    }

    const glm::vec2 local(glm::inverse(parent) * glm::vec4(worldPosition, 0.0f, 1.0f));
    setPose(glm::vec3(local, pose.z));
}

// ------------------------------------------------------------
// Getters
// ------------------------------------------------------------

glm::vec3 Node2d::getPose() const
{
    return pose;
}

glm::vec2 Node2d::getScale() const
{
    return scale;
}

glm::vec3 Node2d::getWorldPose() const
{
    // rotate the axis without this node's scale, so a negative scale is not read as a half turn
    const glm::vec2 x = glm::mat2(getParentModelMatrix()) * glm::vec2(glm::cos(pose.z), glm::sin(pose.z));
    const glm::vec2 position(getModelMatrix()[3]);
    return glm::vec3(position, glm::atan(x.y, x.x));
}

glm::vec2 Node2d::getWorldScale() const
{
    const glm::mat4& model = getModelMatrix();
    const bool parentMirrored = glm::determinant(glm::mat2(getParentModelMatrix())) < 0.0f;
    const float signX = scale.x < 0.0f ? -1.0f : 1.0f;
    const float signY = (scale.y < 0.0f) != parentMirrored ? -1.0f : 1.0f;
    return glm::vec2(
        signX * glm::length(glm::vec2(model[0])),
        signY * glm::length(glm::vec2(model[1]))
    );
}

// ------------------------------------------------------------
// Model Matrix
// ------------------------------------------------------------

glm::mat4 Node2d::computeModelMatrix(const glm::vec3& pose, const glm::vec2& scale)
{
    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(pose.x, pose.y, 0.0f));
    modelMatrix = glm::rotate(modelMatrix, pose.z, glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(modelMatrix, glm::vec3(scale, 1.0f));
}

void Node2d::updateModelMatrix()
{
    setLocalModelMatrix(computeModelMatrix(pose, scale));
}

} // namespace kerf