#pragma once

#include <cstddef>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>


namespace kerf {

// forward declarations
class Scene;

/**
 * @brief Base class for all nodes in the scene
 *
 * keeps the transform, model matrix and node tree for all nodes, 2d and 3d
 * Node2d adds a 2d interface over the same data
 *
 */
class Node3d {
    friend class Scene;

private:
    // transform relative to the parent
    glm::vec3 position;
    glm::quat rotation;
    glm::vec3 scale;

    // global model matrix computed from the matrix "stack"
    glm::mat4 modelMatrix = glm::mat4(1.0f);

    // this node's model matrix
    glm::mat4 localModelMatrix = glm::mat4(1.0f);

    // back pointer to the parent node
    Node3d* parentNode = nullptr;

    // pointers to all child nodes
    std::vector<Node3d*> childNodes;

    // back pointer to scene
    Scene* scene = nullptr;

public:
    explicit Node3d(
        const glm::vec3& position = glm::vec3(0.0f),
        const glm::quat& rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
        const glm::vec3& scale = glm::vec3(1.0f));
    virtual ~Node3d();

    // disable copying and moving TODO implement
    Node3d(const Node3d& other) = delete;
    Node3d(Node3d&& other) = delete;
    Node3d& operator=(const Node3d& other) = delete;
    Node3d& operator=(Node3d&& other) = delete;

    static glm::mat4 computeModelMatrix(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale);

    // node tree management
    void addChild(Node3d* child);
    void removeFromParent();

    // node tree getters
    Node3d* getParent() const;
    Scene* getScene() const;
    std::size_t getChildCount() const;
    Node3d* getChild(std::size_t index) const;

    // transform setters
    void setX(float x);
    void setY(float y);
    void setZ(float z);
    void setPosition(const glm::vec3& position);
    void setRotation(const glm::quat& rotation);
    void setScale(const glm::vec3& scale);

    // does nothing if the parent is scaled to zero
    void setWorldPosition(const glm::vec3& worldPosition);

    // transform getters
    float getX() const;
    float getY() const;
    float getZ() const;
    glm::vec3 getPosition() const;
    glm::quat getRotation() const;
    glm::vec3 getScale() const;

    // without a parent these match getPosition, getRotation and getScale
    // mirroring by a parent is reported as a negated y scale
    glm::vec3 getWorldPosition() const;
    glm::quat getWorldRotation() const;
    glm::vec3 getWorldScale() const;

    // local to world
    const glm::mat4& getModelMatrix() const;

    // local to parent
    const glm::mat4& getLocalModelMatrix() const;

    // parent to world, identity without a parent
    glm::mat4 getParentModelMatrix() const;

    // world to local, computed on each call TODO make this a dirty computation
    glm::mat4 getInverseModelMatrix() const;

    // used for click detection
    glm::vec3 pointToLocalSpace(const glm::vec3& point) const;
    glm::vec2 pointToLocalSpace(const glm::vec2& point) const;

    // live
    virtual void update(float dt);

protected:
    virtual void draw(const glm::mat4& viewProjection);
    virtual void enterScene(Scene* scene);
    virtual void exitScene(Scene* scene);

private:
    // both also update the model matrix of all descendants
    void updateModelMatrix();
    void refreshModelMatrix();

    void unlinkTreeOnly();
    void removeFromScene();
    void propagateScene(Scene* oldScene, Scene* newScene);
    bool isSceneRoot() const;
    bool isDescendantOf(const Node3d* ancestor) const;
};

} // namespace kerf
