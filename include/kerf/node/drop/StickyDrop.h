#pragma once

#include <kerf/node/drop/Drop.h>
#include <kerf/node/drop/PullBack.h>


namespace kerf {

/**
 * @brief Acts as a regular drop but doesn't release ownership of its drag until the drag is placed in another drop.
 * If a drag is taken out of a sticky drop and released outside of a drop, the drag is locked and pulled back to the sticky drop in pullTime seconds.
 * While the drag is returning, it stays locked, so it can't be picked up or taken by another drop.
 * Picking a different drag does not wait for the return to finish.
 * Once the drag has returned, it is unlocked.
 */
class StickyDrop : public Drop {
public:
    struct Params {
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;
        glm::vec4 color = glm::vec4(1.0f);
        Mesh* mesh = nullptr;
        Material* material = nullptr;
        Shader* shader = nullptr;

        // without a surface it is never hovered or clicked
        std::shared_ptr<const Surface> surface = nullptr;

        bool locked = false;
        float pullTime = 1.0f; // seconds
    };

private:
    PullBack pullBack;

public:
    explicit StickyDrop();
    explicit StickyDrop(const Params& params);
    StickyDrop(
        const glm::vec2& position,
        float angle,
        const glm::vec2& scale,
        Mesh* mesh,
        Material* material,
        Shader* shader,
        const std::shared_ptr<const Surface>& surface,
        float pullTime
    );
    ~StickyDrop() override;

    virtual void update(float dt) override;
    virtual void updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff) override;

    // getters
    float getPullTime() const;

    // setters
    void setPullTime(float pullTime);
    void setDrag(Drag* drag) override;

    // can be set to true to induce returning animation
    void setLifted(bool lifted);

protected:
    void onDrop(float dt) override;
    void onPickup(float dt) override;
    bool shouldBeDown(bool wasDown, bool isHovered, bool mouseDown, bool mousePressed) const override;
};

} // namespace kerf
