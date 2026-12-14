#pragma once

namespace kerf {

// forward declarations
class Node3d;
class AbstractCamera;
class Button;
class Mouse;
class Drag;
class InputScope;
class Viewport;

// ------------------------------------------------
// Scene
// ------------------------------------------------

class Scene {
    friend class Node3d;
    friend class Button;

private:

    // ------------------------------------------------
    // node handles
    // ------------------------------------------------

    Node3d* root;

    Button* buttonHead;
    Button* buttonTail;

    Drag* selectedDrag = nullptr;

    // whitelist for button input, nullptr for all buttons
    const InputScope* inputScope = nullptr;

    // ------------------------------------------------
    // camera
    // ------------------------------------------------

    // the one in use, owned by the node tree like every camera
    AbstractCamera* camera = nullptr;

public:
    Scene();
    ~Scene();

    // ------------------------------------------------
    // camera
    // ------------------------------------------------

    // throws if the camera is not a node of this scene, nullptr for none
    // goes back to nullptr when the camera leaves the scene or is deleted
    void setCamera(AbstractCamera* camera);
    AbstractCamera* getCamera() const;

    // ------------------------------------------------
    // node management
    // ------------------------------------------------

    void addNode(Node3d* node);
    void removeNode(Node3d* node);

    // testing functions
    int getButtonCount() const;
    Node3d* getRoot() const;

    void setSelectedDrag(Drag* drag);
    Drag* getSelectedDrag() const;

    // ------------------------------------------------
    // input
    // ------------------------------------------------

    // buttons outside the scope see the mouse as away and released
    void setInputScope(const InputScope* scope);
    const InputScope* getInputScope() const;

    // ------------------------------------------------
    // rendering
    // ------------------------------------------------

    // seen through the camera in use, throws without one
    void draw(const Viewport& viewport) const;

    // ------------------------------------------------
    // updating
    // ------------------------------------------------
    
    // the viewport places the mouse in the world, buttons are left out without a camera
    void update(float dt, Mouse& mouse, const Viewport& viewport);

private:
    Button* getButtonHead() const;
    Button* getButtonTail() const;
};

} // namespace kerf