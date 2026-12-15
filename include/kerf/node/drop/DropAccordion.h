#pragma once

#include <kerf/node/drop/DropBase.h>

#include <vector>


namespace kerf {

// forward declarations
class Drag;

/**
 * @brief A drop target that holds many drags in a row, like a hand of cards.
 *
 * Resting cards are laid out CSS "space-around" along the accordion's axis: n cards
 * over its length each get an equal share and sit centered in it. Once a share is
 * narrower than a card, the cards overlap.
 *
 * A held drag over the accordion that it would accept is the "pending" card. It gets
 * its own slot in the order (the gap) at the share under the cursor, and releasing it
 * commits exactly that order. This is the only path: a card picked up from this
 * accordion, from another target, or from nowhere is handled the same way, which
 * also makes reordering fall out for free. A held card the row still keeps (locked
 * row, or a sticky row) is pending at its home slot while the cursor is elsewhere.
 *
 * The axis is the accordion's local x (index 0 at local -x), so it follows the
 * accordion's position and rotation. For a vertical column with index 0 at the top,
 * rotate it by -pi/2. The length of the row does not depend on the surface, which only
 * decides where the mouse has to be.
 */
class DropAccordion : public DropBase {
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
    };

private:
    struct Item {
        Drag* drag;
        glm::vec2 pos; // (along, across) the axis, relative to the center, world units
    };

    std::vector<Item> items;
    float length = 2.0f; // local, see getLength
    float followSpeed;
    float itemLayer = 1.0f;
    int capacity = -1;

    Drag* pending = nullptr;
    int pendingIndex = -1;

public:
    explicit DropAccordion();
    explicit DropAccordion(const Params& params);
    DropAccordion(
        const glm::vec2& position,
        float angle,
        const glm::vec2& scale,
        Mesh* mesh,
        Material* material,
        Shader* shader,
        const std::shared_ptr<const Surface>& surface,
        float followSpeed = 14.0f,
        float length = 2.0f
    );
    ~DropAccordion() override;

    virtual void updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff) override;

    // Cards in order, with the pending card (if any) inserted where it would land.
    std::vector<Drag*> getOrder() const;

    // getters
    Drag* getPending() const;     // nullptr when no card is about to land
    int getPendingIndex() const;  // -1 when none
    int getCount() const;         // resting cards only, excludes pending
    Drag* getDrag(int index) const;
    int getCapacity() const;
    float getFollowSpeed() const;
    float getItemLayer() const;
    float getLength() const;      // world length along the axis

    // setters
    void setCapacity(int capacity);          // -1 = unlimited
    void setFollowSpeed(float followSpeed);  // <= 0 snaps instantly
    void setItemLayer(float layer);          // card i draws at layer + i * 0.01

    // Setup: park drag at index (-1 = end). Refuses if locked, full, or the drag is
    // already parked somewhere. Returns true if inserted.
    bool insertDrag(Drag* drag, int index = -1);

protected:
    bool canAccept(const Drag* incoming) const override;
    void accept(Drag* incoming) override;
    void forgetDrag(Drag* leaving) override;

    // ------------------------------------------------------------
    // Hooks for subclasses (StickyDropAccordion)
    // ------------------------------------------------------------

    // False (default): a card picked up leaves the row at once. True: the row keeps it
    // while carried; it stays pending at its home slot until another target claims it.
    virtual bool keepsCarried() const;

    // Step a resting card from pos toward its slot target (both in frame space).
    // Default: smooth follow at followSpeed.
    virtual glm::vec2 moveItem(Drag* drag, const glm::vec2& pos, const glm::vec2& target, float dt);

    // world <-> (along, across) the axis, relative to the center
    glm::vec2 toFrame(const glm::vec2& world) const;
    glm::vec2 toWorld(const glm::vec2& frame) const;

private:
    glm::vec2 axis() const;
    int indexOf(const Drag* drag) const;
    // insertion index for a card at world, among the other cards (excluding moving)
    int slotUnder(const glm::vec2& world, const Drag* moving) const;
    void layout(float dt, bool mousePressed);
};

} // namespace kerf
