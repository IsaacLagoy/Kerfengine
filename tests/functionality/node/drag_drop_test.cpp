#include "Harness.h"

using namespace kerf;
using namespace kerf::test;

namespace {

Drop* addDrop(TestApp& app, const std::string& name, const glm::vec2& position)
{
    Drop* drop = new Drop({
        .position = position,
        .scale = glm::vec2(0.2f),
        .color = glm::vec4(0.3f, 0.35f, 0.45f, 1.0f),
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .surface = std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)),
    });
    drop->setName(name);
    app.scene.addNode(drop);
    return drop;
}

Drag* addDrag(TestApp& app, const std::string& name, const glm::vec2& position)
{
    Drag* drag = new Drag({
        .position = position,
        .scale = glm::vec2(0.12f),
        .layer = 1.0f,
        .color = glm::vec4(0.9f, 0.45f, 0.25f, 1.0f),
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .surface = std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)),
    });
    drag->setName(name);
    app.scene.addNode(drag);
    return drag;
}

} // namespace

TEST_CASE("a drop claims a drag released over it")
{
    TestApp app({ .size = glm::ivec2(400, 300) });
    const glm::vec2 start(-0.6f, 0.0f);
    const glm::vec2 slot(0.5f, 0.1f);
    Drop* drop = addDrop(app, "slot", slot);
    Drag* drag = addDrag(app, "card", start);

    int drops = 0;
    int pickups = 0;
    drop->setOnDropCallback([&](float) { ++drops; });
    drop->setOnPickupCallback([&](float) { ++pickups; });

    // held off center, it keeps its offset to the cursor
    app.mouse.moveTo(start + glm::vec2(0.05f, 0.0f));
    app.mouse.press();
    CHECK(app.scene.getSelectedDrag() == drag);
    app.mouse.moveTo(glm::vec2(0.0f, 0.5f), 4);
    CHECK(glm::vec2(drag->getWorldPosition()) == near(glm::vec2(-0.05f, 0.5f)));
    CHECK(drop->getDrag() == nullptr);

    // snaps to the center when released
    app.mouse.moveTo(slot + glm::vec2(0.1f, 0.1f), 4);
    app.mouse.release();
    app.step();
    CHECK(drop->getDrag() == drag);
    CHECK(drops == 1);
    CHECK(app.scene.getSelectedDrag() == nullptr);
    CHECK(glm::vec2(drag->getWorldPosition()) == near(slot));
    app.mouse.leave();
    app.checkGolden("card_in_slot");

    // and leaves again
    app.mouse.drag(slot, start);
    CHECK(drop->getDrag() == nullptr);
    CHECK(pickups == 1);
    CHECK(glm::vec2(drag->getWorldPosition()) == near(start));
}

TEST_CASE("a full or locked drop refuses a drag")
{
    TestApp app({ .size = glm::ivec2(400, 300) });
    Drop* drop = addDrop(app, "slot", glm::vec2(0.0f));
    Drag* first = addDrag(app, "first", glm::vec2(-0.6f, 0.0f));
    Drag* second = addDrag(app, "second", glm::vec2(0.6f, 0.0f));

    drop->setLocked(true);
    app.mouse.drag(glm::vec2(-0.6f, 0.0f), glm::vec2(0.0f));
    CHECK(drop->getDrag() == nullptr);

    drop->setLocked(false);
    app.mouse.drag(glm::vec2(0.0f), glm::vec2(0.05f));
    CHECK(drop->getDrag() == first);

    // released over the full drop, it stays where it was let go
    app.mouse.drag(glm::vec2(0.6f, 0.0f), glm::vec2(0.15f, 0.0f));
    CHECK(drop->getDrag() == first);
    CHECK(glm::vec2(second->getWorldPosition()) == near(glm::vec2(0.15f, 0.0f)));
}

TEST_CASE("nodes outside of the input scope ignore the mouse")
{
    TestApp app({ .size = glm::ivec2(400, 300) });
    Drag* inside = addDrag(app, "inside", glm::vec2(-0.5f, 0.0f));
    Drag* outside = addDrag(app, "outside", glm::vec2(0.5f, 0.0f));
    InputScope scope;
    scope.add(inside);
    app.scene.setInputScope(&scope);

    app.mouse.drag(glm::vec2(0.5f, 0.0f), glm::vec2(0.5f, 0.4f));
    CHECK(glm::vec2(outside->getPosition()) == near(glm::vec2(0.5f, 0.0f)));
    app.mouse.drag(glm::vec2(-0.5f, 0.0f), glm::vec2(-0.5f, 0.4f));
    CHECK(glm::vec2(inside->getPosition()) == near(glm::vec2(-0.5f, 0.4f)));
}
