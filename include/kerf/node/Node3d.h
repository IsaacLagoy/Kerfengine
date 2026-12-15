#pragma once

#include <cstddef>
#include <string>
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

public:
    struct Params {
        glm::vec3 position = glm::vec3(0.0f);
        glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 scale = glm::vec3(1.0f);
    };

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

    // optional label for debugging, does not need to be unique
    std::string name;

public:
    // ------------------------------------------------------------
    // Rule of 5
    // ------------------------------------------------------------

    explicit Node3d();

    explicit Node3d(
        const glm::vec3& position,
        const glm::quat& rotation,
        const glm::vec3& scale
    );

    explicit Node3d(const Params& params);

    // deletes all chlidren too
    virtual ~Node3d();

    // disable copying and moving TODO implement
    Node3d(const Node3d& other) = delete;
    Node3d(Node3d&& other) = delete;
    Node3d& operator=(const Node3d& other) = delete;
    Node3d& operator=(Node3d&& other) = delete;

    // ------------------------------------------------------------
    // Functions
    // ------------------------------------------------------------

    // live
    virtual void update(float dt);

    // the 2d one takes a point on the z = 0 plane and leaves out how far it is from the plane of this node
    glm::vec3 pointToLocalSpace(const glm::vec3& point) const;
    glm::vec2 pointToLocalSpace(const glm::vec2& point) const;

    // node tree management
    void addChild(Node3d* child);
    void removeFromParent();

    // ------------------------------------------------------------
    // Getters
    // ------------------------------------------------------------

    // transforms
    float getX() const;
    float getY() const;
    float getZ() const;
    glm::vec3 getPosition() const;
    glm::quat getRotation() const;
    glm::vec3 getScale() const;

    // world transforms
    glm::vec3 getWorldPosition() const;
    glm::quat getWorldRotation() const;

    // mirroring by a parent is reported as a negated y scale
    glm::vec3 getWorldScale() const;

    const std::string& getName() const;

    // node tree
    Node3d* getParent() const;
    Scene* getScene() const;
    std::size_t getChildCount() const;
    Node3d* getChild(std::size_t index) const;

    // local to world
    const glm::mat4& getModelMatrix() const;

    // local to parent
    const glm::mat4& getLocalModelMatrix() const;

    // parent to world, identity without a parent
    glm::mat4 getParentModelMatrix() const;

    // world to local, computed on each call TODO make this a dirty computation
    glm::mat4 getInverseModelMatrix() const;

    // ------------------------------------------------------------
    // Setters
    // ------------------------------------------------------------

    void setName(const std::string& name);

    // transforms
    void setX(float x);
    void setY(float y);
    void setZ(float z);
    void setPosition(const glm::vec3& position);
    void setRotation(const glm::quat& rotation);
    void setScale(const glm::vec3& scale);

    // does nothing if the parent is scaled to zero
    // TODO maybe add a debug mode to Kerfengine where this throws a warning if parent scale is 0
    void setWorldPosition(const glm::vec3& worldPosition);

    // turns the node so that its local axis points at the target in world space, ignoring its own scale
    // keeps the local y axis as upright as possible, or turns the shortest way if the axis or the target is straight up or down
    // does nothing if the target is on the node or infinite, the axis is zero or the parent is scaled to zero
    void lookat3d(const glm::vec3& target, const glm::vec3& axis = glm::vec3(0.0f, 0.0f, -1.0f));

protected:
    virtual void draw(const glm::mat4& viewProjection);

    // parent to world for directions, override if the node does not follow the parent's scale
    virtual glm::mat3 getParentAxes() const;

    // hooks for adding self to other scene datastructures
    virtual void enterScene(Scene* scene);
    virtual void exitScene(Scene* scene);

private:
    // both also update the model matrix of all descendants
    void updateModelMatrix();
    void refreshModelMatrix();

    // scene operations
    void unlinkTreeOnly();
    void removeFromScene();
    void propagateScene(Scene* oldScene, Scene* newScene);

    // checks
    bool isSceneRoot() const;
    bool isDescendantOf(const Node3d* ancestor) const;
};

} // namespace kerf
