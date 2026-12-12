#pragma once

#include <glm/glm.hpp>

#include <kerf/node/Node.h>

namespace kerf {

class Node2d : public Node {
private:
    // x (right), y (up), r (rads)
    glm::vec3 pose;
    glm::vec2 scale;

public:
    explicit Node2d(const glm::vec3& pose = glm::vec3(0.0f), const glm::vec2& scale = glm::vec2(1.0f));
    virtual ~Node2d();

    Node2d(const Node2d& other) = delete;
    Node2d(Node2d&& other) = delete;
    Node2d& operator=(const Node2d& other) = delete;
    Node2d& operator=(Node2d&& other) = delete;

    static glm::mat4 computeModelMatrix(const glm::vec3& pose, const glm::vec2& scale);

    void setPose(const glm::vec3& pose);
    void setScale(const glm::vec2& scale);

    // move to a world position, keeping the rotation
    // does nothing if the parent is scaled to zero
    void setWorldPosition(const glm::vec2& worldPosition);

    glm::vec3 getPose() const;
    glm::vec2 getScale() const;

    // without a parent these match getPose (rotation wrapped to +-pi) and getScale
    // mirroring by a parent is reported as a negated y scale
    glm::vec3 getWorldPose() const;
    glm::vec2 getWorldScale() const;

private:
    void updateModelMatrix();
};

} // namespace kerf