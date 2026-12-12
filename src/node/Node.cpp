#include <kerf/node/Node.h>  
#include <kerf/scene/Scene.h>
#include <algorithm>


namespace kerf {
    
Node::Node() : modelMatrix(glm::mat4(1.0f)) {}

Node::~Node() 
{
    unlinkTreeOnly();
    scene = nullptr;

    std::vector<Node*> children = std::move(childNodes);
    childNodes.clear();
    for (Node* child : children)
    {
        child->parentNode = nullptr;
        delete child;
    }
}

void Node::addChild(Node* child)
{
    if (!child || child == this || child->isSceneRoot())
    {
        return;
    }

    if (isDescendantOf(child))
    {
        return;
    }

    if (child->parentNode == this)
    {
        return;
    }

    Scene* oldScene = child->scene;
    Scene* newScene = scene;

    child->unlinkTreeOnly();
    childNodes.push_back(child);
    child->parentNode = this;
    child->refreshModelMatrix();

    if (oldScene != newScene)
    {
        child->propagateScene(oldScene, newScene);
    }
}

void Node::removeFromParent()
{
    if (!parentNode || isSceneRoot())
    {
        return;
    }

    if (scene)
    {
        scene->getRoot()->addChild(this);
        return;
    }

    removeFromScene();
}

void Node::removeFromScene()
{
    if (isSceneRoot())
    {
        return;
    }

    Scene* oldScene = scene;
    unlinkTreeOnly();
    refreshModelMatrix();

    if (oldScene)
    {
        propagateScene(oldScene, nullptr);
    }
}

Node* Node::getParent() const
{
    return parentNode;
}

Scene* Node::getScene() const
{
    return scene;
}

std::size_t Node::getChildCount() const
{
    return childNodes.size();
}

Node* Node::getChild(std::size_t index) const
{
    if (index >= childNodes.size())
    {
        return nullptr;
    }

    return childNodes[index];
}

const glm::mat4& Node::getModelMatrix() const 
{ 
    return modelMatrix; 
}

const glm::mat4& Node::getLocalModelMatrix() const
{
    return localModelMatrix;
}

glm::mat4 Node::getParentModelMatrix() const
{
    return parentNode ? parentNode->modelMatrix : glm::mat4(1.0f);
}

glm::mat4 Node::getInverseModelMatrix() const
{
    return glm::inverse(modelMatrix);
}

glm::vec3 Node::pointToLocalSpace(const glm::vec3& point) const
{
    return glm::vec3(getInverseModelMatrix() * glm::vec4(point, 1.0f));
}

glm::vec2 Node::pointToLocalSpace(const glm::vec2& point) const
{
    return glm::vec2(getInverseModelMatrix() * glm::vec4(point, 0.0f, 1.0f));
}

void Node::update(float dt)
{
    for (Node* child : childNodes)
    {
        child->update(dt);
    }
}

void Node::draw(const glm::mat4& viewProjection)
{    
    for (Node* child : childNodes)
    {
        child->draw(viewProjection);
    }
}

void Node::enterScene(Scene* scene)
{
    (void) scene;
}

void Node::exitScene(Scene* scene)
{
    (void) scene;
}

void Node::unlinkTreeOnly()
{
    if (!parentNode) 
    {
        return;
    }

    auto& siblings = parentNode->childNodes;
    siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
    parentNode = nullptr;
}

void Node::propagateScene(Scene* oldScene, Scene* newScene)
{
    if (oldScene)
    {
        exitScene(oldScene);
    }

    scene = newScene;

    if (newScene)
    {
        enterScene(newScene);
    }

    for (Node* child : childNodes)
    {
        child->propagateScene(oldScene, newScene);
    }
}

bool Node::isSceneRoot() const
{
    return scene && scene->getRoot() == this;
}

bool Node::isDescendantOf(const Node* ancestor) const
{
    if (!ancestor)
    {
        return false;
    }

    for (const Node* node = parentNode; node; node = node->parentNode)
    {
        if (node == ancestor)
        {
            return true;
        }
    }

    return false;
}

// ------------------------------------------------------------
// Update Model Matrix
// ------------------------------------------------------------

void Node::setLocalModelMatrix(const glm::mat4& localModelMatrix)
{
    this->localModelMatrix = localModelMatrix;
    refreshModelMatrix();
}

void Node::refreshModelMatrix()
{
    modelMatrix = getParentModelMatrix() * localModelMatrix;

    // update children's model matrix
    for (Node* child : childNodes)
    {
        child->refreshModelMatrix();
    }
}

} // namespace kerf