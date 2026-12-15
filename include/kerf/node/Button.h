#pragma once

#include <kerf/node/model/Model2d.h>
#include <kerf/shared/Structs.h>
#include <kerf/surface/Surface.h>
#include <functional>
#include <memory>
#include <optional>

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

        // without a surface it is never hovered or clicked
        std::shared_ptr<const Surface> surface = nullptr;
    };

private:
    // surfaces never change, so buttons can share one
    std::shared_ptr<const Surface> surface;

    std::function<void(float dt)> onDownCallback;
    std::function<void(float dt)> onUpCallback;
    std::function<void(float dt)> onPressedCallback;
    std::function<void(float dt)> onReleasedCallback;
    std::function<void(float dt)> onHoverCallback;
    std::function<void(float dt)> onLeaveCallback;

    bool isDown = false;

    // empty unless hovered
    std::optional<RayHit> mouseHit;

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
        const std::shared_ptr<const Surface>& surface
    );

    ~Button();

    virtual void updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff);

    // ------------------------------------------------------------
    // Getters
    // ------------------------------------------------------------

    const std::shared_ptr<const Surface>& getSurface() const { return surface; }
    bool getIsDown() const { return isDown; }
    bool getIsHovered() const { return mouseHit.has_value(); }
    bool getLockCallbacks() const { return lockCallbacks; }

    // where the mouse is on the surface in world space, empty unless hovered
    const std::optional<RayHit>& getMouseHit() const { return mouseHit; }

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