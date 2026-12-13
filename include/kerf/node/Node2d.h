#pragma once

#include <glm/glm.hpp>

#include <kerf/node/Node3d.h>

namespace kerf {

/**
 * @brief 2d interface over a Node3d, stores nothing of its own
 *
 * the 3d setters stay available, so a 2d node can still be tilted
 * use offsets for the layers of child nodes, they add to the parent's layer
 */
class Node2d : public Node3d {
public:
    explicit Node2d(const glm::vec2& position = glm::vec2(0.0f), float angle = 0.0f, const glm::vec2& scale = glm::vec2(1.0f));
    virtual ~Node2d();

    // glm would silently narrow an (x, y, angle) pose to a position
    explicit Node2d(const glm::vec3& pose) = delete;

    Node2d(const Node2d& other) = delete;
    Node2d(Node2d&& other) = delete;
    Node2d& operator=(const Node2d& other) = delete;
    Node2d& operator=(Node2d&& other) = delete;

    // keep the 3d overloads visible next to the 2d ones
    using Node3d::setPosition;
    using Node3d::setRotation;
    using Node3d::setScale;
    using Node3d::setWorldPosition;

    // keeps the layer
    void setPosition(const glm::vec2& position);

    // around z in radians, replaces any tilt
    void setRotation(float angle);

    // keeps the z scale
    void setScale(const glm::vec2& scale);

    // keeps the layer, does nothing if the parent is scaled to zero
    void setWorldPosition(const glm::vec2& worldPosition);

    // another name for z
    void setLayer(float layer);
    float getLayer() const;

    // around z in radians, wrapped to +-pi
    float getAngle() const;
    float getWorldAngle() const;
};

} // namespace kerf
