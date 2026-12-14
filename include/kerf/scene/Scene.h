#pragma once

namespace kerf {

// forward declarations
class Node3d;
class RigidBody;
class Camera;
class Button;
class Mouse;
class Drag;
class InputScope;

// ------------------------------------------------
// Scene
// ------------------------------------------------

class Scene {
    friend class Node3d;
    friend class RigidBody;
    friend class Button;

private:

    // ------------------------------------------------
    // node handles
    // ------------------------------------------------

    Node3d* root;

    RigidBody* rigidBodyHead;
    RigidBody* rigidBodyTail;

    Button* buttonHead;
    Button* buttonTail;

    Drag* selectedDrag = nullptr;

    // whitelist for button input, nullptr for all buttons
    const InputScope* inputScope = nullptr;

    // ------------------------------------------------
    // camera
    // ------------------------------------------------

    Camera* camera = nullptr;

public:
    Scene();
    ~Scene();

    // ------------------------------------------------
    // camera
    // ------------------------------------------------

    void setCamera(Camera* camera);
    Camera* getCamera() const;

    // ------------------------------------------------
    // node management
    // ------------------------------------------------

    void addNode(Node3d* node);
    void removeNode(Node3d* node);

    // testing functions
    int getRigidBodyCount() const;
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

    void draw() const;

    // ------------------------------------------------
    // updating
    // ------------------------------------------------
    
    void update(float dt, Mouse& mouse);

private:
    RigidBody* getRigidBodyHead() const;
    RigidBody* getRigidBodyTail() const;
    Button* getButtonHead() const;
    Button* getButtonTail() const;
};

} // namespace kerf