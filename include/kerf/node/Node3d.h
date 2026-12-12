#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <kerf/node/Node.h>


namespace kerf {

class Node3d : public Node {
private:
    glm::vec3 position;
    glm::quat rotation;
    glm::vec3 scale;

public: 
    explicit Node3d(
        const glm::vec3& position = glm::vec3(0.0f),
        const glm::quat& rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
        const glm::vec3& scale = glm::vec3(1.0f));
    virtual ~Node3d();

    Node3d(const Node3d& other) = delete;
    Node3d(Node3d&& other) = delete;
    Node3d& operator=(const Node3d& other) = delete;
    Node3d& operator=(Node3d&& other) = delete;

    static glm::mat4 computeModelMatrix(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale);

    void setPosition(const glm::vec3& position);
    void setRotation(const glm::quat& rotation);
    void setScale(const glm::vec3& scale);

    glm::vec3 getPosition() const;
    glm::quat getRotation() const;
    glm::vec3 getScale() const;

    // without a parent these match getPosition, getRotation and getScale
    // mirroring by a parent is reported as a negated x scale
    glm::vec3 getWorldPosition() const;
    glm::quat getWorldRotation() const;
    glm::vec3 getWorldScale() const;

private:
    void updateModelMatrix();
};

} // namespace kerf