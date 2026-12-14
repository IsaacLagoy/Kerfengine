#include <kerf/node/Button.h>
#include <kerf/scene/Scene.h>


namespace kerf {
    
Button::Button() : Button(Params{}) {}

Button::Button(const Params& params) :
    Model2d({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
        .color = params.color,
        .mesh = params.mesh,
        .material = params.material,
        .shader = params.shader,
    }),
    collider(params.collider)
{}

Button::Button(
    const glm::vec2& position,
    float angle,
    const glm::vec2& scale,
    Mesh* mesh,
    Material* material,
    Shader* shader,
    const Collider2D& collider
) :
    Model2d(position, angle, scale, glm::vec4(1.0f), mesh, material, shader),
    collider(collider)
{}

Button::~Button()
{
    unlinkButton();
}

void Button::updateButton(float dt, const glm::vec2& mousePosition, bool mouseDown, bool mousePressed, bool forceOff)
{
    bool wasDown = isDown;
    bool wasHovered = isHovered;

    // forced off
    if (forceOff)
    {
        mouseDown = false;
        mousePressed = false;
    }

    // nothing to hit without a collider
    const bool hasCollider = collider.type != ColliderType::INVALID;
    isHovered = !forceOff && hasCollider && collider.isPointInside(pointToLocalSpace(mousePosition));

    isDown = shouldBeDown(wasDown, isHovered, mouseDown, mousePressed);
    const bool isPressed = isHovered && mousePressed;

    if (!wasDown && isDown)
    {
        onDown(dt);
    }

    if (wasDown && !isDown)
    {
        onUp(dt);
    }

    if (wasHovered && !isHovered)
    {
        onLeave(dt);
    }

    if (!wasHovered && isHovered)
    {
        onHover(dt);
    }

    if (isPressed) 
    {
        onPressed(dt);
    }

    if (!isPressed)
    {
        onReleased(dt);
    }
}

bool Button::shouldBeDown(bool wasDown, bool isHovered, bool mouseDown, bool mousePressed) const
{
    // mouseDown = press edge this frame; mousePressed = button currently held.
    // Latch only if the press started on this button
    // keep it until release so
    // dragging onto a button does not count as a click.
    return mousePressed && (wasDown || (mouseDown && isHovered));
}

void Button::onDown(float dt)
{
    if (onDownCallback && !lockCallbacks)
    {
        onDownCallback(dt);
    }
}

void Button::onUp(float dt)
{
    if (onUpCallback && !lockCallbacks)
    {
        onUpCallback(dt);
    }
}

void Button::onPressed(float dt)
{
    if (onPressedCallback && !lockCallbacks)
    {
        onPressedCallback(dt);
    }
}

void Button::onReleased(float dt)
{
    if (onReleasedCallback && !lockCallbacks)
    {
        onReleasedCallback(dt);
    }
}

void Button::onHover(float dt)
{
    if (onHoverCallback && !lockCallbacks)
    {
        onHoverCallback(dt);
    }
}

void Button::onLeave(float dt)
{
    if (onLeaveCallback && !lockCallbacks)
    {
        onLeaveCallback(dt);
    }
}

void Button::insertButton(Button* pos)
{
    unlinkButton();

    this->nextButton = pos;
    this->prevButton = pos->prevButton;
    pos->prevButton->nextButton = this;
    pos->prevButton = this;
}

void Button::enterScene(Scene* scene)
{
    insertButton(scene->getButtonTail());
}

void Button::exitScene(Scene* /*scene*/)
{
    unlinkButton();
}

void Button::unlinkButton()
{
    if (prevButton)
    {
        prevButton->nextButton = nextButton;
    }

    if (nextButton)
    {
        nextButton->prevButton = prevButton;
    }

    nextButton = nullptr;
    prevButton = nullptr;
}

} // namespace kerf