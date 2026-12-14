#include <kerf/node/Node3d.h>
#include <kerf/scene/Scene.h>
#include <kerf/shared/Math.h>
#include <algorithm>


namespace kerf {

namespace {

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// directions closer to vertical than this have no upright side
constexpr float kMinUpright = 1e-4f;

// part of the vector that is perpendicular to a unit direction
glm::vec3 rejectFrom(const glm::vec3& vector, const glm::vec3& direction)
{
    return vector - glm::dot(vector, direction) * direction;
}

// both need to be perpendicular, only the direction needs unit length
glm::mat3 makeBasis(const glm::vec3& direction, const glm::vec3& up)
{
    const glm::vec3 unitUp = glm::normalize(up);
    return glm::mat3(direction, unitUp, glm::cross(direction, unitUp));
}

} // namespace

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

Node3d::Node3d() : Node3d(Params{}) {}

Node3d::Node3d(const Params& params) : Node3d(params.position, params.rotation, params.scale) {}

Node3d::Node3d(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale) :
    position(position),
    rotation(rotation),
    scale(scale)
{
    updateModelMatrix();
}

Node3d::~Node3d() 
{
    unlinkTreeOnly();
    scene = nullptr;

    std::vector<Node3d*> children = std::move(childNodes);
    childNodes.clear();
    for (Node3d* child : children)
    {
        child->parentNode = nullptr;
        delete child;
    }
}

// ------------------------------------------------------------
// Node Tree
// ------------------------------------------------------------

void Node3d::addChild(Node3d* child)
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

void Node3d::removeFromParent()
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

void Node3d::removeFromScene()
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

Node3d* Node3d::getParent() const
{
    return parentNode;
}

Scene* Node3d::getScene() const
{
    return scene;
}

std::size_t Node3d::getChildCount() const
{
    return childNodes.size();
}

Node3d* Node3d::getChild(std::size_t index) const
{
    if (index >= childNodes.size())
    {
        return nullptr;
    }

    return childNodes[index];
}

// ------------------------------------------------------------
// Name
// ------------------------------------------------------------

const std::string& Node3d::getName() const
{
    return name;
}

void Node3d::setName(const std::string& name)
{
    this->name = name;
}

// ------------------------------------------------------------
// Transform Setters
// ------------------------------------------------------------

void Node3d::setX(float x)
{
    setPosition(glm::vec3(x, position.y, position.z));
}

void Node3d::setY(float y)
{
    setPosition(glm::vec3(position.x, y, position.z));
}

void Node3d::setZ(float z)
{
    setPosition(glm::vec3(position.x, position.y, z));
}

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

void Node3d::setWorldPosition(const glm::vec3& worldPosition)
{
    const glm::mat4 parent = getParentModelMatrix();
    if (glm::determinant(parent) == 0.0f)
    {
        return;
    }

    setPosition(glm::vec3(glm::inverse(parent) * glm::vec4(worldPosition, 1.0f)));
}

void Node3d::lookat3d(const glm::vec3& target, const glm::vec3& axis)
{
    const glm::mat3 parent = getParentAxes();
    if (glm::determinant(parent) == 0.0f)
    {
        return;
    }

    // solve in the parent's space, where this node only rotates
    const glm::mat3 worldToParent = glm::inverse(parent);
    const glm::vec3 toTarget = worldToParent * (target - getWorldPosition());
    if (!hasDirection(toTarget) || !hasDirection(axis))
    {
        return;
    }

    const glm::vec3 from = glm::normalize(axis);
    const glm::vec3 to = glm::normalize(toTarget);
    const glm::vec3 fromUp = rejectFrom(kUp, from);
    const glm::vec3 toUp = rejectFrom(glm::normalize(worldToParent * kUp), to);

    // no upright side to line up, so keep as much of the current rotation as possible
    if (glm::length(fromUp) < kMinUpright || glm::length(toUp) < kMinUpright)
    {
        setRotation(glm::normalize(glm::quat(rotation * from, to) * rotation));
        return;
    }

    setRotation(glm::normalize(glm::quat_cast(makeBasis(to, toUp) * glm::transpose(makeBasis(from, fromUp)))));
}

// ------------------------------------------------------------
// Transform Getters
// ------------------------------------------------------------

float Node3d::getX() const
{
    return position.x;
}

float Node3d::getY() const
{
    return position.y;
}

float Node3d::getZ() const
{
    return position.z;
}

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
    return glm::vec3(modelMatrix[3]);
}

glm::quat Node3d::getWorldRotation() const
{
    // leave out this node's scale, so a negative scale does not affect the rotation
    glm::mat3 axes = glm::mat3(getParentModelMatrix()) * glm::mat3_cast(rotation);

    // a mirrored basis is not a rotation, getWorldScale carries the flip instead
    if (glm::determinant(axes) < 0.0f)
    {
        axes[1] = -axes[1];
    }

    // a parent scaled to zero has no direction to read
    const glm::vec3 normal = glm::cross(axes[0], axes[1]);
    if (glm::length(axes[0]) == 0.0f || glm::length(normal) == 0.0f)
    {
        return rotation;
    }

    // keep the x axis and square up the rest, a sheared parent skews them
    const glm::vec3 x = glm::normalize(axes[0]);
    const glm::vec3 z = glm::normalize(normal);
    return glm::normalize(glm::quat_cast(glm::mat3(x, glm::cross(z, x), z)));
}

glm::vec3 Node3d::getWorldScale() const
{
    const bool parentMirrored = glm::determinant(glm::mat3(getParentModelMatrix())) < 0.0f;
    const float signX = scale.x < 0.0f ? -1.0f : 1.0f;
    const float signY = (scale.y < 0.0f) != parentMirrored ? -1.0f : 1.0f;
    const float signZ = scale.z < 0.0f ? -1.0f : 1.0f;
    return glm::vec3(
        signX * glm::length(glm::vec3(modelMatrix[0])),
        signY * glm::length(glm::vec3(modelMatrix[1])),
        signZ * glm::length(glm::vec3(modelMatrix[2]))
    );
}

// ------------------------------------------------------------
// Model Matrix Getters
// ------------------------------------------------------------

const glm::mat4& Node3d::getModelMatrix() const 
{ 
    return modelMatrix; 
}

const glm::mat4& Node3d::getLocalModelMatrix() const
{
    return localModelMatrix;
}

glm::mat4 Node3d::getParentModelMatrix() const
{
    return parentNode ? parentNode->modelMatrix : glm::mat4(1.0f);
}

glm::mat3 Node3d::getParentAxes() const
{
    return glm::mat3(getParentModelMatrix());
}

glm::mat4 Node3d::getInverseModelMatrix() const
{
    return glm::inverse(modelMatrix);
}

glm::vec3 Node3d::pointToLocalSpace(const glm::vec3& point) const
{
    return glm::vec3(getInverseModelMatrix() * glm::vec4(point, 1.0f));
}

glm::vec2 Node3d::pointToLocalSpace(const glm::vec2& point) const
{
    return glm::vec2(getInverseModelMatrix() * glm::vec4(point, 0.0f, 1.0f));
}

// ------------------------------------------------------------
// Live
// ------------------------------------------------------------

void Node3d::update(float dt)
{
    for (Node3d* child : childNodes)
    {
        child->update(dt);
    }
}

void Node3d::draw(const glm::mat4& viewProjection)
{    
    for (Node3d* child : childNodes)
    {
        child->draw(viewProjection);
    }
}

void Node3d::enterScene(Scene* scene)
{
    (void) scene;
}

void Node3d::exitScene(Scene* scene)
{
    (void) scene;
}

void Node3d::unlinkTreeOnly()
{
    if (!parentNode) 
    {
        return;
    }

    auto& siblings = parentNode->childNodes;
    siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
    parentNode = nullptr;
}

void Node3d::propagateScene(Scene* oldScene, Scene* newScene)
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

    for (Node3d* child : childNodes)
    {
        child->propagateScene(oldScene, newScene);
    }
}

bool Node3d::isSceneRoot() const
{
    return scene && scene->getRoot() == this;
}

bool Node3d::isDescendantOf(const Node3d* ancestor) const
{
    if (!ancestor)
    {
        return false;
    }

    for (const Node3d* node = parentNode; node; node = node->parentNode)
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

void Node3d::updateModelMatrix()
{
    localModelMatrix = computeModelMatrix(position, rotation, scale);
    refreshModelMatrix();
}

void Node3d::refreshModelMatrix()
{
    modelMatrix = getParentModelMatrix() * localModelMatrix;

    // update children's model matrix
    for (Node3d* child : childNodes)
    {
        child->refreshModelMatrix();
    }
}

} // namespace kerf
