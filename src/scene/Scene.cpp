#include <kerf/scene/Scene.h>
#include <kerf/scene/InputScope.h>
#include <kerf/node/Node3d.h>
#include <kerf/node/Button.h>
#include <kerf/node/camera/AbstractCamera.h>
#include <kerf/node/Drag.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/input/Mouse.h>
#include <kerf/shared/Const.h>
#include <glm/glm.hpp>
#include <stdexcept>


namespace kerf {

Scene::Scene()
{
    // create root node
    root = new Node3d();
    root->scene = this;

    // create button doubly-linked list
    buttonHead = new Button();
    buttonTail = new Button();
    buttonHead->nextButton = buttonTail;
    buttonTail->prevButton = buttonHead;

    // create selected drag
    selectedDrag = nullptr;
}

Scene::~Scene()
{
    delete root;
    delete buttonHead;
    delete buttonTail;

    selectedDrag = nullptr;
}

void Scene::setCamera(AbstractCamera* camera)
{
    if (camera && camera->getNode().getScene() != this)
    {
        throw std::invalid_argument(ANSI_RED + "[Scene] setCamera requires a camera that was added to this scene" + ANSI_RESET);
    }
    this->camera = camera;
}

AbstractCamera* Scene::getCamera() const
{
    return camera;
}

// ------------------------------------------------
// node management
// ------------------------------------------------

void Scene::addNode(Node3d* node)
{
    if (!node)
    {
        return;
    }

    root->addChild(node);
}

void Scene::removeNode(Node3d* node)
{
    if (!node || node == root)
    {
        return;
    }

    node->removeFromScene();
}

int Scene::getButtonCount() const
{
    int count = 0;
    for (Button* button = buttonHead->nextButton; button != buttonTail; button = button->nextButton)
    {
        ++count;
    }
    return count;
}

void Scene::setSelectedDrag(Drag* drag)
{
    selectedDrag = drag;
}

Drag* Scene::getSelectedDrag() const
{
    return selectedDrag;
}

// ------------------------------------------------
// input
// ------------------------------------------------

void Scene::setInputScope(const InputScope* scope)
{
    inputScope = scope;
}

const InputScope* Scene::getInputScope() const
{
    return inputScope;
}

Node3d* Scene::getRoot() const
{
    return root;
}

Button* Scene::getButtonHead() const
{
    return buttonHead;
}

Button* Scene::getButtonTail() const
{
    return buttonTail;
}

// ------------------------------------------------
// rendering
// ------------------------------------------------

void Scene::draw(const Viewport& viewport) const
{
    if (!camera)
    {
        throw std::runtime_error(ANSI_RED + "[Scene] draw requires a camera, see Scene::setCamera" + ANSI_RESET);
    }

    // Camera once per frame; each model/text bind()s its own shader and
    // writes uViewProjection after that bind.
    const glm::mat4 viewProjection = camera->getProjection().getMatrix(viewport) * camera->getView();

    // draw node tree
    root->draw(viewProjection);
}

// ------------------------------------------------
// updating
// ------------------------------------------------

void Scene::update(float dt, Mouse& mouse, const Viewport& viewport)
{
    // update node tree
    root->update(dt);

    // buttons need a camera to place the mouse in the world
    if (!camera)
    {
        return;
    }

    // update buttons
    const glm::vec2 mousePosition = mouse.mouseWorld(*camera, viewport);

    // a perspective camera may not see the plane the mouse is placed on
    const bool mouseAway = glm::any(glm::isinf(mousePosition));
    const bool mouseDown = mouse.getLeftDown();
    const bool mousePressed = mouse.getLeftPressed();

    // read once so a callback that changes the scope only takes effect next frame
    const InputScope* scope = inputScope;

    for (Button* button = buttonTail->prevButton; button != buttonHead; button = button->prevButton)
    {
        if (mouseAway || (scope && !scope->contains(button)))
        {
            // hovers end and held buttons release, but nothing new is clicked
            button->updateButton(dt, mousePosition, false, false, true);
            continue;
        }

        button->updateButton(dt, mousePosition, mouseDown, mousePressed, false);
    }

    // Drops claim selectedDrag in onUp; clear only after every button has updated.
    if (!mousePressed)
    {
        selectedDrag = nullptr;
    }
}

} // namespace kerf