#pragma once

#include <kerf/node/drop/DropBase.h>


namespace kerf {

// forward declarations
class Drag;

/**
 * @brief A drop target that holds at most one drag.
 *
 * Locking, callbacks, and the claim flow live in DropBase.
 */
class Drop : public DropBase {
public:
    // adds no settings of its own
    using Params = DropBase::Params;

private:
    Drag* drag = nullptr;

public:
    explicit Drop();
    explicit Drop(const Params& params);
    Drop(const glm::vec2& position, float angle, const glm::vec2& scale, Mesh* mesh, Material* material, Shader* shader, const std::shared_ptr<const Surface>& surface);
    ~Drop();

    virtual void updateButton(float dt, const Ray& mouseRay, bool mouseDown, bool mousePressed, bool forceOff) override;

    // getters
    Drag* getDrag() const;

    // setters
    virtual void setDrag(Drag* drag);

protected:
    bool canAccept(const Drag* incoming) const override;
    void accept(Drag* incoming) override;
    void forgetDrag(Drag* leaving) override;

    void assignParkedDrop(Drag* drag);
};

} // namespace kerf
