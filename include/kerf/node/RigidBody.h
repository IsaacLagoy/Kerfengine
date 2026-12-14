#pragma once

#include <kerf/node/Model2d.h>
#include <kerf/physics/collision/Collider2D.h>


namespace kerf {
    
// forward declarations
class Scene;
class Shader;

class RigidBody : public Model2d {
    friend class Scene;

public:
    struct Params {
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;
        glm::vec4 color = glm::vec4(1.0f);

        // without a collider it has no mass
        Collider2D collider = Collider2D();

        float density = 1.0f;
        glm::vec2 velocity = glm::vec2(0.0f);
        float angularVelocity = 0.0f; // radians per second
    };

private:
    float density = -1.0f;
    float mass = -1.0f;
    glm::vec2 velocity = glm::vec2(0.0f);
    float angularVelocity = 0.0f; // radians per second
    Collider2D collider;

    RigidBody* nextRigidBody = nullptr;
    RigidBody* prevRigidBody = nullptr;

public:
    explicit RigidBody();
    explicit RigidBody(const Params& params);
    RigidBody(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const Collider2D& collider, float density, const glm::vec2& velocity, float angularVelocity);
    ~RigidBody();

    virtual void update(float dt) override;

    const Collider2D& getCollider() const { return collider; }

protected:
    void insertRigidBody(RigidBody* pos);
    void unlinkRigidBody();
    virtual void enterScene(Scene* scene) override;
    virtual void exitScene(Scene* scene) override;

private:
    void initMass();
};

} // namespace kerf