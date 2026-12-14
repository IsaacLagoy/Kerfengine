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
        .collider = params.collider,
    }),
    locked(params.locked)
{}

Drag::Drag(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const Collider2D& collider)
    : Button(position, angle, scale, mesh, material, shader, collider)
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

void Drag::updateButton(float dt, const glm::vec2& mousePosition, bool mouseDown, bool mousePressed, bool forceOff)
{
    // Hit-test while locked (hover only); locked drags cannot be picked up in onDown.
    // Do not clear selectedDrag: another drag may be picked up during the return.
    Button::updateButton(dt, mousePosition, mouseDown, mousePressed, forceOff);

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

    const glm::vec2 current = glm::vec2(getWorldPosition());
    if (!wasDragging)
    {
        // grab offset in world space, first frame has no previous mouse sample
        relativePosition = mousePosition - current;
    }

    const glm::vec2 target = mousePosition - relativePosition;
    velocity = target - current;
    setWorldPosition(target);
    wasDragging = true;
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