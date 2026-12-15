#include "Harness.h"

#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

using namespace kerf;
using namespace kerf::test;

namespace {

const float FOV = glm::radians(60.0f);
const glm::vec3 X_AXIS(1.0f, 0.0f, 0.0f);
const glm::vec3 Y_AXIS(0.0f, 1.0f, 0.0f);
const glm::vec4 RED(1.0f, 0.0f, 0.0f, 1.0f);

// the quad spans +-1
std::shared_ptr<const Surface> card()
{
    return std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f));
}

Camera3d* useCamera(TestApp& app, const Projection& projection, const glm::vec3& position, const glm::vec3& target)
{
    Camera3d* camera = new Camera3d({ .position = position, .projection = projection });
    camera->lookat3d(target);
    app.scene.addNode(camera);
    app.scene.setCamera(camera);
    return camera;
}

glm::vec2 mouseOnScreen(TestApp& app)
{
    return app.engine.getMouse().getScreenPosition();
}

glm::vec2 onScreen(TestApp& app, const glm::vec3& world)
{
    return app.scene.getCamera()->worldToScreen(app.engine.getViewport(), world);
}

glm::vec3 toWorld(const Node3d& node, const glm::vec3& local)
{
    return glm::vec3(node.getModelMatrix() * glm::vec4(local, 1.0f));
}

} // namespace

TEST_CASE("buttons are hovered where they are drawn")
{
    struct Placement { std::string name; float layer; glm::quat rotation; glm::vec3 parentScale; };
    const std::vector<Placement> placements = {
        { "layer 0", 0.0f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f) },
        { "layer 0.5", 0.5f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f) },
        { "layer -0.5", -0.5f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f) },
        { "tilted", 0.2f, glm::angleAxis(1.0f, glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f))), glm::vec3(1.0f) },
        { "stretched parent", 0.2f, glm::angleAxis(0.5f, X_AXIS), glm::vec3(1.5f, 0.7f, 2.0f) },
    };

    const OrthographicProjection orthographic(1.0f);
    const PerspectiveProjection perspective(FOV);
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective })
    {
        for (const bool isTilted : { false, true })
        {
            for (const Placement& placement : placements)
            {
                CAPTURE(placement.name);
                CAPTURE(isTilted);
                TestApp app({ .size = glm::ivec2(200, 100) });
                const float z = perspective.getFramingZ(1.0f);
                const Camera3d& camera = isTilted
                    ? *useCamera(app, *projection, glm::vec3(-0.5f, -1.2f, z), glm::vec3(0.1f, -0.2f, 0.0f))
                    : *useCamera(app, *projection, glm::vec3(0.0f, 0.0f, z), glm::vec3(0.0f));

                Node3d* parent = new Node3d({ .position = glm::vec3(0.1f, 0.0f, 0.0f), .scale = placement.parentScale });
                // off the pixel grid, the rasterizer leaves out pixel centers right on an edge
                Button* button = new Button({
                    .position = glm::vec2(0.16f, 0.1f),
                    .scale = glm::vec2(0.2f, 0.1f),
                    .layer = placement.layer,
                    .color = RED,
                    .mesh = TestApp::quad(),
                    .material = TestApp::white(),
                    .surface = card(),
                });
                button->setRotation(placement.rotation);
                parent->addChild(button);
                app.scene.addNode(parent);
                app.step();

                const PixelData screen = app.engine.readScreen();
                int drawn = 0;
                int wrong = 0;
                for (int y = 0; y < screen.height; ++y)
                {
                    for (int x = 0; x < screen.width; ++x)
                    {
                        const Ray ray = camera.screenToRay(app.engine.getViewport(), glm::vec2(x, y) + 0.5f);
                        button->updateButton(0.0f, ray, false, false, false);
                        const bool isDrawn = screen.at(x, y) == near(RED, 0.01f);
                        drawn += isDrawn ? 1 : 0;
                        wrong += isDrawn == button->getIsHovered() ? 0 : 1;
                    }
                }
                CHECK(drawn > 100);

                // pixels right on the edge may round either way
                CHECK(wrong <= 4);
            }
        }
    }
}

TEST_CASE("the scene aims at buttons off layer 0")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    const PerspectiveProjection perspective(FOV);
    app.camera.setProjection(perspective);
    app.camera.setLayer(perspective.getFramingZ(1.0f));

    Button* button = new Button({ .position = glm::vec2(0.5f, 0.2f), .scale = glm::vec2(0.1f), .layer = 0.5f, .surface = card() });
    app.scene.addNode(button);

    // straight below on layer 0 is somewhere else on the screen
    app.mouse.moveTo(glm::vec2(0.5f, 0.2f));
    CHECK(!button->getIsHovered());
    app.mouse.moveTo(button->getWorldPosition());
    CHECK(button->getIsHovered());
    CHECK(button->getMouseHit()->position == near(button->getWorldPosition(), 1e-3f));
    CHECK(button->getMouseHit()->normal == near(glm::vec3(0.0f, 0.0f, 1.0f)));

    app.mouse.press();
    CHECK(button->getIsDown());
    app.mouse.release();

    // not once it is behind the camera
    button->setLayer(5.0f);
    app.mouse.moveTo(glm::vec2(0.5f, 0.2f));
    CHECK(!button->getIsHovered());
}

TEST_CASE("buttons can share a surface of any shape")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    const std::shared_ptr<const Surface> ball = std::make_shared<SphereSurface>(1.0f);
    Button* front = new Button({ .position = glm::vec2(-0.3f, 0.0f), .surface = ball });
    Button* back = new Button({ .position = glm::vec2(0.3f, 0.0f), .surface = ball });
    for (Button* button : { front, back })
    {
        button->setScale(glm::vec3(0.2f));
        app.scene.addNode(button);
    }
    useCamera(app, PerspectiveProjection(FOV), glm::vec3(-2.0f, 0.0f, 0.0f), glm::vec3(0.0f));

    // from the side, the nearer ball is in front of the other one
    app.mouse.moveTo(glm::vec3(0.0f));
    CHECK(front->getIsHovered());
    CHECK(back->getIsHovered());
    CHECK(front->getMouseHit()->position == near(glm::vec3(-0.5f, 0.0f, 0.0f), 1e-3f));
    CHECK(front->getMouseHit()->normal == near(glm::vec3(-1.0f, 0.0f, 0.0f), 1e-3f));
    CHECK(front->getMouseHit()->distance < back->getMouseHit()->distance);

    app.mouse.moveTo(glm::vec3(0.0f, 0.25f, 0.0f));
    CHECK(!front->getIsHovered());
    CHECK(!back->getIsHovered());
}

TEST_CASE("a drag keeps the point it was grabbed at under the mouse")
{
    struct Board { std::string name; glm::vec3 position; glm::quat rotation; glm::vec3 camera; };
    const std::vector<Board> boards = {
        { "flat", glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 2.0f) },
        { "raised and seen at a slant", glm::vec3(0.0f, 0.0f, 0.4f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(0.5f, -1.5f, 2.0f) },
        { "tilted", glm::vec3(0.0f), glm::angleAxis(0.7f, X_AXIS), glm::vec3(0.0f, -1.0f, 2.0f) },
        { "wall", glm::vec3(0.0f), glm::angleAxis(glm::half_pi<float>(), Y_AXIS), glm::vec3(2.0f, 0.3f, 0.2f) },
    };

    const OrthographicProjection orthographic(1.0f);
    const PerspectiveProjection perspective(FOV);
    for (const Projection* projection : std::initializer_list<const Projection*>{ &orthographic, &perspective })
    {
        for (const Board& setup : boards)
        {
            CAPTURE(setup.name);
            TestApp app({ .size = glm::ivec2(400, 200) });
            useCamera(app, *projection, setup.camera, setup.position);
            Node3d* board = new Node3d({ .position = setup.position, .rotation = setup.rotation });
            Drag* drag = new Drag({ .position = glm::vec2(-0.2f, 0.1f), .radians = 0.3f, .scale = glm::vec2(0.1f), .layer = 0.05f, .surface = card() });
            board->addChild(drag);
            app.scene.addNode(board);

            // grabbed near a corner, then moved across the board
            const glm::vec3 grab = toWorld(*drag, glm::vec3(0.6f, -0.5f, 0.0f));
            app.mouse.moveTo(grab);
            app.mouse.press();
            CHECK(app.scene.getSelectedDrag() == drag);
            app.mouse.moveTo(toWorld(*board, glm::vec3(0.3f, -0.2f, 0.05f)), 4);
            CHECK(onScreen(app, toWorld(*drag, glm::vec3(0.6f, -0.5f, 0.0f))) == near(mouseOnScreen(app), 0.05f));
            CHECK(drag->getLayer() == 0.05f);
            CHECK(drag->getRadians() == near(0.3f));
            app.mouse.release();
        }
    }
}

TEST_CASE("a held drag waits while the mouse points past its plane")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    useCamera(app, PerspectiveProjection(FOV), glm::vec3(0.0f, -3.0f, 0.4f), glm::vec3(0.0f));
    Drag* drag = new Drag({ .scale = glm::vec2(0.2f), .surface = card() });
    app.scene.addNode(drag);

    app.mouse.moveTo(glm::vec3(0.0f));
    app.mouse.press();
    app.mouse.moveTo(glm::vec3(0.2f, 0.5f, 0.0f));
    const glm::vec3 position = drag->getWorldPosition();
    CHECK(position == near(glm::vec3(0.2f, 0.5f, 0.0f), 1e-3f));

    // above the horizon
    app.mouse.moveTo(glm::vec3(0.0f, 50.0f, 4.0f));
    app.step(2);
    CHECK(drag->getWorldPosition() == position);
    CHECK(drag->getVelocity() == glm::vec2(0.0f));
    CHECK(app.scene.getSelectedDrag() == drag);

    app.mouse.moveTo(glm::vec3(-0.3f, 0.2f, 0.0f));
    CHECK(drag->getWorldPosition() == near(glm::vec3(-0.3f, 0.2f, 0.0f), 1e-3f));
}

TEST_CASE("a card raised when it is picked up follows the mouse on its new layer")
{
    TestApp app({ .size = glm::ivec2(200, 100) });
    useCamera(app, PerspectiveProjection(FOV), glm::vec3(0.3f, -0.5f, 1.8f), glm::vec3(0.0f));
    Drag* drag = new Drag({ .scale = glm::vec2(0.1f), .surface = card() });
    drag->setOnPickupCallback([drag](float) { drag->setLayer(0.4f); });
    app.scene.addNode(drag);

    app.mouse.moveTo(glm::vec3(0.0f));
    app.mouse.press();
    app.mouse.moveTo(glm::vec3(0.4f, 0.2f, 0.0f), 3);
    CHECK(drag->getLayer() == 0.4f);

    // the offset to the mouse was taken on the new layer
    const glm::vec3 held = drag->getWorldPosition() + glm::vec3(drag->getRelativePosition(), 0.0f);
    CHECK(onScreen(app, held) == near(mouseOnScreen(app), 0.05f));
}

TEST_CASE("drops under perspective take a card released over where they are drawn")
{
    TestApp app({ .size = glm::ivec2(400, 200) });
    const PerspectiveProjection perspective(FOV);
    app.camera.setProjection(perspective);
    app.camera.setLayer(perspective.getFramingZ(1.0f));

    Drop* drop = new Drop({ .position = glm::vec2(0.6f, 0.0f), .scale = glm::vec2(0.1f), .surface = card() });
    Drag* drag = new Drag({ .position = glm::vec2(-0.5f, 0.0f), .scale = glm::vec2(0.05f), .layer = 0.3f, .surface = card() });
    app.scene.addNode(drop);
    app.scene.addNode(drag);

    // right above the drop on the layer of the card is not over the drop on the screen
    app.mouse.drag(drag->getWorldPosition(), glm::vec3(0.6f, 0.0f, 0.3f));
    CHECK(drop->getDrag() == nullptr);
    CHECK(drag->getWorldPosition() == near(glm::vec3(0.6f, 0.0f, 0.3f), 1e-3f));

    app.mouse.drag(drag->getWorldPosition(), drop->getWorldPosition());
    CHECK(drop->getDrag() == drag);
    CHECK(glm::vec2(drag->getWorldPosition()) == near(glm::vec2(0.6f, 0.0f)));
    CHECK(drag->getLayer() == 0.3f);
}

TEST_CASE("accordion slots are found where the mouse meets the row")
{
    TestApp app({ .size = glm::ivec2(400, 200) });
    const PerspectiveProjection perspective(FOV);
    app.camera.setProjection(perspective);
    app.camera.setLayer(perspective.getFramingZ(1.0f));

    // one unit long, it does not matter that the surface is longer
    DropAccordion* row = new DropAccordion({
        .position = glm::vec2(0.3f, -0.1f),
        .scale = glm::vec2(0.5f, 0.1f),
        .layer = 0.5f,
        .surface = std::make_shared<BoxSurface>(glm::vec3(3.0f, 2.0f, 0.0f)),
        .followSpeed = 0.0f,
        .itemLayer = 0.55f,
    });
    app.scene.addNode(row);
    CHECK(row->getLength() == near(1.0f));

    std::vector<Drag*> cards;
    for (const char* name : { "a", "b", "c" })
    {
        Drag* drag = new Drag({ .scale = glm::vec2(0.05f), .surface = card() });
        drag->setName(name);
        app.scene.addNode(drag);
        row->insertDrag(drag);
        cards.push_back(drag);
    }
    app.step();
    CHECK(cards[0]->getWorldPosition() == near(glm::vec3(0.3f - 1.0f / 3.0f, -0.1f, 0.55f)));

    // each card is picked up where it is drawn, the slot follows the mouse on the row
    app.mouse.moveTo(cards[0]->getWorldPosition());
    app.mouse.press();
    CHECK(app.scene.getSelectedDrag() == cards[0]);
    app.mouse.moveTo(toWorld(*row, glm::vec3(0.8f, 0.5f, 0.0f)), 4);
    CHECK(row->getPendingIndex() == 2);
    app.mouse.moveTo(toWorld(*row, glm::vec3(-0.1f, 0.5f, 0.0f)), 4);
    CHECK(row->getPendingIndex() == 1);
    app.mouse.moveTo(toWorld(*row, glm::vec3(1.2f, -0.5f, 0.0f)), 4);
    CHECK(row->getPendingIndex() == 2);

    // past the end of the row but still on its surface
    app.mouse.release();
    CHECK(row->getOrder() == std::vector<Drag*>{ cards[1], cards[2], cards[0] });
}
