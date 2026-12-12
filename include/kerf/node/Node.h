#pragma once

#include <cstddef>
#include <vector>
#include <glm/glm.hpp>


namespace kerf {

// forward declarations
class Scene;

/**
 * @brief Base class for all nodes in the scene
 *
 * keeps the internal structure for all nodes, 2d and 3d
 * controls the model matrix and node tree
 * 
 */
class Node {
    friend class Scene;

private:
    // global model matrix computed from the matrix "stack"
    glm::mat4 modelMatrix = glm::mat4(1.0f);

    // this node's model matrix
    glm::mat4 localModelMatrix = glm::mat4(1.0f);

    // back pointer to the parent node
    Node* parentNode = nullptr;

    // pointers to all child nodes
    std::vector<Node*> childNodes;

    // back pointer to scene
    Scene* scene = nullptr;

public:
    Node();
    virtual ~Node();

    // disable copying and moving TODO implement
    Node(const Node& other) = delete;
    Node(Node&& other) = delete;
    Node& operator=(const Node& other) = delete;
    Node& operator=(Node&& other) = delete;

    // node tree management
    void addChild(Node* child);
    void removeFromParent();

    // node tree getters
    Node* getParent() const;
    Scene* getScene() const;
    std::size_t getChildCount() const;
    Node* getChild(std::size_t index) const;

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
    // also updates the model matrix of this node and its descendants
    void setLocalModelMatrix(const glm::mat4& localModelMatrix);

    virtual void draw(const glm::mat4& viewProjection);
    virtual void enterScene(Scene* scene);
    virtual void exitScene(Scene* scene);

private:
    void refreshModelMatrix();
    void unlinkTreeOnly();
    void removeFromScene();
    void propagateScene(Scene* oldScene, Scene* newScene);
    bool isSceneRoot() const;
    bool isDescendantOf(const Node* ancestor) const;
};

} // namespace kerf
