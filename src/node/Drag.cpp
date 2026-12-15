#include <kerf/node/Drag.h>
#include <kerf/node/drop/DropBase.h>
#include <kerf/scene/Scene.h>


namespace kerf {

Drag::Drag() : Drag(Params{}) {}

Drag::Drag(const Params& params) :
    Button({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
        .color = params.color,
        .mesh = params.mesh,
        .material = params.material,
        .shader = params.shader,
        .surface = params.surface,
    }),
    locked(params.locked)
{}

Drag::Drag(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const std::shared_ptr<const Surface>& surface)
    : Button(position, angle, scale, mesh, material, shader, surface)
{}

Drag::~Drag()
{
    DropBase* parked = parkedDrop;
    parkedDrop = nullptr;
    if (parked)
    {
        parked->forgetDrag(this);
    }
}

void Drag::updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff)
{
    // Hit-test while locked (hover only); locked drags cannot be picked up in onDown.
    // Do not clear selectedDrag: another drag may be picked up during the return.
    Button::updateButton(dt, mouseRay, mouseDown, mousePressed, forceOff);

    if (locked)
    {
        wasDragging = false;
        velocity = glm::vec2(0.0f);
        return;
    }

    // Follow the mouse only while this drag is selected and the button is held.
    // selectedDrag stays set until Scene::update ends so drops can claim on release.
    if (!isDragging() || !mousePressed)
    {
        wasDragging = false;
        velocity = glm::vec2(0.0f);
        return;
    }

    // stays in hand but does not move while the mouse points past its plane
    const std::optional<glm::vec3> mouse = mouseOnLayer(mouseRay);
    if (!mouse)
    {
        velocity = glm::vec2(0.0f);
        return;
    }

    const glm::vec3 current = getWorldPosition();
    if (!wasDragging)
    {
        // grab offset in world space, first frame has no previous mouse sample
        relativePosition = *mouse - current;
    }

    // only x and y are set, so rounding never moves it off its layer
    const glm::vec3 target = *mouse - relativePosition;
    velocity = glm::vec2(target - current);
    setPosition(glm::vec2(glm::inverse(getParentModelMatrix()) * glm::vec4(target, 1.0f)));
    wasDragging = true;
}

std::optional<glm::vec3> Drag::mouseOnLayer(const Ray& mouseRay) const
{
    // x and y of the parent span the plane, a tilt of the drag itself does not matter
    const glm::mat3 parent(getParentModelMatrix());
    const glm::vec3 normal = glm::cross(parent[0], parent[1]);
    const float distance = glm::dot(getWorldPosition() - mouseRay.origin, normal) / glm::dot(mouseRay.direction, normal);

    // also false for nan, when the parent is scaled to zero
    if (!(distance >= 0.0f && distance < INFINITY_FLOAT) || glm::determinant(parent) == 0.0f)
    {
        return std::nullopt;
    }
    return mouseRay.origin + mouseRay.direction * distance;
}

void Drag::setOnDropCallback(const std::function<void(float)>& callback)
{
    onDropCallback = callback;
}

void Drag::setOnPickupCallback(const std::function<void(float)>& callback)
{
    onPickupCallback = callback;
}

void Drag::setAcceptDropCallback(const std::function<bool(const DropBase*)>& callback)
{
    acceptDropCallback = callback;
}

void Drag::onDown(float dt)
{
    if (locked)
    {
        Button::onDown(dt);
        return;
    }

    // reserve self as selected drag
    if (getScene()->getSelectedDrag() == nullptr)
    {
        setLocked(false);
        getScene()->setSelectedDrag(this);
        onPickup(dt);
    }

    // preserve button onDown callback
    Button::onDown(dt);
}

void Drag::onUp(float dt)
{
    // Leave selectedDrag set for the rest of this frame so a Drop::onUp can claim it.
    if (isDragging())
    {
        onDrop(dt);
    }
    Button::onUp(dt);
}

void Drag::onDrop(float dt)
{
    if (onDropCallback)
    {
        onDropCallback(dt);
    }
}
void Drag::onPickup(float dt)
{
    if (onPickupCallback)
    {
        onPickupCallback(dt);
    }
}

bool Drag::isDragging() const
{
    return getScene()->getSelectedDrag() == this;
}

} // namespace kerf