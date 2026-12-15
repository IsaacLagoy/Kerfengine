#pragma once

#include <kerf/node/Button.h>


namespace kerf {

// forward declarations
class DropBase;

// ------------------------------------------------
// Drag
// ------------------------------------------------

class Drag : public Button {
    friend class DropBase;

public:
    struct Params {
        // node 2d 
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;

        // model 2d
        glm::vec4 color = glm::vec4(1.0f);
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;

        // without a surface it is never hovered or clicked
        std::shared_ptr<const Surface> surface = nullptr;

        bool locked = false;
    };

private:
    glm::vec3 relativePosition = glm::vec3(0.0f); // world space, from the node to the mouse
    glm::vec2 velocity = glm::vec2(0.0f); // world space, uses dt
    bool wasDragging = false;
    DropBase* parkedDrop = nullptr;

    std::function<void(float)> onDropCallback;
    std::function<void(float)> onPickupCallback;
    std::function<bool(const DropBase*)> acceptDropCallback;

    bool locked = false;

public:
    explicit Drag();
    explicit Drag(const Params& params);
    Drag(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const std::shared_ptr<const Surface>& surface);
    ~Drag();

    virtual void updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff) override;

    // getters
    glm::vec2 getRelativePosition() const { return glm::vec2(relativePosition); }
    const glm::vec2& getVelocity() const { return velocity; }

    // setters
    void setOnDropCallback(const std::function<void(float)>& callback);
    void setOnPickupCallback(const std::function<void(float)>& callback);

    // drops this drag may be claimed by, unset accepts every drop
    void setAcceptDropCallback(const std::function<bool(const DropBase*)>& callback);

    bool isLocked() const { return locked; }
    void setLocked(bool locked) { this->locked = locked; }

protected:
    virtual void onDown(float dt) override;
    virtual void onUp(float dt) override;

    virtual void onDrop(float dt);
    virtual void onPickup(float dt);

private:
    bool isDragging() const;

    // where the mouse is on the plane this drag moves in, empty if it does not point there
    std::optional<glm::vec3> mouseOnLayer(const Ray& mouseRay) const;
};

} // namespace kerf