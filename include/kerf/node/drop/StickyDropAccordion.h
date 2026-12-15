#pragma once

#include <kerf/node/drop/DropAccordion.h>
#include <kerf/node/drop/PullBack.h>

#include <unordered_map>


namespace kerf {

/**
 * @brief A DropAccordion whose cards follow the StickyDrop rules.
 *
 * The row keeps ownership of a card until another target claims it. A card that is
 * picked up keeps its slot: at the cursor while over the row, at its home slot
 * otherwise. Released outside any target, it is locked and pulled back to that slot
 * in pullTime seconds, then unlocked. While returning it can't be picked up or
 * claimed by another target. Several cards can return at once, and picking a
 * different card does not wait for a return to finish.
 */
class StickyDropAccordion : public DropAccordion {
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
        float length = 2.0f; // along local x, scales with the node
        float followSpeed = 14.0f; // <= 0 snaps instantly
        int capacity = -1; // -1 = unlimited
        float itemLayer = 1.0f;
        float pullTime = 1.0f; // seconds
    };

private:
    float pullTime;
    std::unordered_map<const Drag*, PullBack> pulls; // one per card in the row

public:
    explicit StickyDropAccordion();
    explicit StickyDropAccordion(const Params& params);
    StickyDropAccordion(
        const glm::vec2& position,
        float angle,
        const glm::vec2& scale,
        Mesh* mesh,
        Material* material,
        Shader* shader,
        const std::shared_ptr<const Surface>& surface,
        float pullTime,
        float followSpeed = 14.0f,
        float length = 2.0f
    );
    ~StickyDropAccordion() override;

    virtual void update(float dt) override;

    // getters
    float getPullTime() const;
    bool isReturning(const Drag* drag) const;

    // setters
    void setPullTime(float pullTime);

    // Like StickyDrop::setLifted, for one card in this row: true starts a return to its
    // slot (unless one is running), false cancels a return.
    void setLifted(Drag* drag, bool lifted);

protected:
    bool keepsCarried() const override;
    glm::vec2 moveItem(Drag* drag, const glm::vec2& pos, const glm::vec2& target, float dt) override;
    void forgetDrag(Drag* leaving) override;

private:
    PullBack& pullFor(const Drag* drag);
};

} // namespace kerf
