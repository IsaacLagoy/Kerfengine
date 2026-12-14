#include <kerf/node/RigidBody.h>
#include <kerf/scene/Scene.h>


namespace kerf {

RigidBody::RigidBody() : RigidBody(Params{}) {}

RigidBody::RigidBody(const Params& params) :
    Model2d({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
        .mesh = params.mesh,
        .material = params.material,
        .shader = params.shader,
        .color = params.color,
    }),
    density(params.density),
    velocity(params.velocity),
    angularVelocity(params.angularVelocity),
    collider(params.collider)
{
    initMass();
}

RigidBody::RigidBody(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const Collider2D& collider, float density, const glm::vec2& velocity, float angularVelocity) :
    Model2d(position, angle, scale, mesh, material, shader),
    density(density),
    velocity(velocity),
    angularVelocity(angularVelocity),
    collider(collider)
{
    initMass();
}

RigidBody::~RigidBody()
{
    unlinkRigidBody();
}

void RigidBody::initMass()
{
    if (collider.type == ColliderType::INVALID) {
        mass = -1.0f;
        return;
    }

    mass = collider.getMass(density, getScale());
}

void RigidBody::update(float dt)
{
    setPosition(glm::vec2(getPosition()) + velocity * dt);

    // turn on top of the current rotation, so a tilted body keeps its tilt
    const glm::quat turn = glm::angleAxis(angularVelocity * dt, glm::vec3(0.0f, 0.0f, 1.0f));
    setRotation(glm::normalize(turn * getRotation()));

    Model2d::update(dt);
}

void RigidBody::insertRigidBody(RigidBody* pos)
{
    unlinkRigidBody();

    this->nextRigidBody = pos;
    this->prevRigidBody = pos->prevRigidBody;
    pos->prevRigidBody->nextRigidBody = this;
    pos->prevRigidBody = this;
}

void RigidBody::enterScene(Scene* scene)
{
    insertRigidBody(scene->getRigidBodyTail());
}

void RigidBody::exitScene(Scene* /*scene*/)
{
    unlinkRigidBody();
}

void RigidBody::unlinkRigidBody()
{
    if (prevRigidBody) {
        prevRigidBody->nextRigidBody = nextRigidBody;
    }

    if (nextRigidBody) {
        nextRigidBody->prevRigidBody = prevRigidBody;
    }

    nextRigidBody = nullptr;
    prevRigidBody = nullptr;
}

} // namespace kerf