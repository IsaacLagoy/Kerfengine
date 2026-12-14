#pragma once

#include <kerf/node/Model2d.h>
#include <kerf/physics/collision/Collider2D.h>
#include <functional>

namespace kerf {

// forward declarations
class Scene;
class Shader;

// ------------------------------------------------
// Button
// ------------------------------------------------

class Button : public Model2d {
    friend class Scene;

public:
    struct Params {
        // node 2d params
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;

        // model params
        glm::vec4 color = glm::vec4(1.0f);
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;

        // without a collider it is never hovered or clicked
        Collider2D collider = Collider2D();
    };

private:
    Collider2D collider;

    std::function<void(float dt)> onDownCallback;
    std::function<void(float dt)> onUpCallback;
    std::function<void(float dt)> onPressedCallback;
    std::function<void(float dt)> onReleasedCallback;
    std::function<void(float dt)> onHoverCallback;
    std::function<void(float dt)> onLeaveCallback;

    bool isDown = false;
    bool isHovered = false;

    bool lockCallbacks = false;

    // data structue
    Button* nextButton = nullptr;
    Button* prevButton = nullptr;

public:
    // ------------------------------------------------------------
    // Rule of 5
    // ------------------------------------------------------------
    
    explicit Button();

    explicit Button(const Params& params);

    Button(
        const glm::vec2& position, 
        float angle, 
        const glm::vec2& scale, 
        Mesh* mesh, 
        Material* material, 
        Shader* shader, 
        const Collider2D& collider
    );

    ~Button();

    virtual void updateButton(float dt, const glm::vec2& mousePosition, bool mouseDown, bool mousePressed, bool forceOff);

    // ------------------------------------------------------------
    // Getters
    // ------------------------------------------------------------

    const Collider2D& getCollider() const { return collider; }
    bool getIsDown() const { return isDown; }
    bool getIsHovered() const { return isHovered; }
    bool getLockCallbacks() const { return lockCallbacks; }

    // ------------------------------------------------------------
    // Setters
    // ------------------------------------------------------------

    void setOnDownCallback(std::function<void(float dt)> callback) { onDownCallback = callback; }
    void setOnUpCallback(std::function<void(float dt)> callback) { onUpCallback = callback; }
    void setOnPressedCallback(std::function<void(float dt)> callback) { onPressedCallback = callback; }
    void setOnReleasedCallback(std::function<void(float dt)> callback) { onReleasedCallback = callback; }
    void setOnHoverCallback(std::function<void(float dt)> callback) { onHoverCallback = callback; }
    void setOnLeaveCallback(std::function<void(float dt)> callback) { onLeaveCallback = callback; }

    void setLockCallbacks(bool lock) { lockCallbacks = lock; }

protected:
    virtual void onDown(float dt);
    virtual void onUp(float dt);
    virtual void onPressed(float dt);
    virtual void onReleased(float dt);
    virtual void onHover(float dt);
    virtual void onLeave(float dt);

    // overridable for drop
    virtual bool shouldBeDown(bool wasDown, bool isHovered, bool mouseDown, bool mousePressed) const;

private:
    // controlling the button data structure
    void insertButton(Button* pos);
    void unlinkButton();
    virtual void enterScene(Scene* scene) override;
    virtual void exitScene(Scene* scene) override;
    
};

} // namespace kerf