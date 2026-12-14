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
    struct Params {
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f; 
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;
    };

public:
    // ------------------------------------------------------------
    // Rule of 5
    // ------------------------------------------------------------

    explicit Node2d();
    
    explicit Node2d(
        const glm::vec2& position, 
        float radians, 
        const glm::vec2& scale
    );

    explicit Node2d(const Params& params);

    virtual ~Node2d();

    Node2d(const Node2d& other) = delete;
    Node2d(Node2d&& other) = delete;
    Node2d& operator=(const Node2d& other) = delete;
    Node2d& operator=(Node2d&& other) = delete;

    // keep the 3d overloads visible next to the 2d ones
    using Node3d::setPosition;
    using Node3d::setRotation;
    using Node3d::setScale;
    using Node3d::setWorldPosition;

    // ------------------------------------------------------------
    // Getters
    // ------------------------------------------------------------

    // another name for z
    float getLayer() const;

    // around z in radians, wrapped to +-pi
    float getRadians() const;
    float getWorldRadians() const;

    // ------------------------------------------------------------
    // Setters
    // ------------------------------------------------------------

    // keeps the layer
    void setPosition(const glm::vec2& position);

    // around z in radians, replaces any tilt
    void setRadians(float radians);

    // keeps the z scale
    void setScale(const glm::vec2& scale);

    // keeps the layer, does nothing if the parent is scaled to zero
    void setWorldPosition(const glm::vec2& worldPosition);

    // another name for z
    void setLayer(float layer);

    // turns the node so that its local direction at angle points at the target in world space, ignoring its own scale
    // the angle is in radians from the local x axis, replaces any tilt
    // does nothing if the target is on the node or infinite, or the parent is scaled to zero
    void lookat2d(const glm::vec2& target, float angle = 0.0f);
};

} // namespace kerf
