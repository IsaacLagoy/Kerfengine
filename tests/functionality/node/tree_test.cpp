#include "Harness.h"

#include <kerf/shared/Math.h>

#include <cmath>

using namespace kerf;
using namespace kerf::test;

namespace {

RigidBody* makeBody(const glm::vec2& velocity)
{
    return new RigidBody({
        .scale = glm::vec2(0.1f),
        .collider = Collider2D::box(1.0f, 1.0f),
        .velocity = velocity,
    });
}

Button* makeButton(const glm::vec2& position)
{
    return new Button({
        .position = position,
        .scale = glm::vec2(0.1f),
        .collider = Collider2D::box(1.0f, 1.0f),
    });
}

// world position, rotation and scale should rebuild the model matrix
void checkWorldMatchesMatrix(const Node3d& node)
{
    CHECK(computeModelMatrix(node.getWorldPosition(), node.getWorldRotation(), node.getWorldScale()) == near(node.getModelMatrix()));
}

// exposes the matrix the background is drawn with
class TestTextbox : public Textbox {
public:
    using Textbox::Textbox;
    using Textbox::getTextboxModelMatrix;
};

} // namespace

TEST_CASE("node tree")
{
    Camera camera(800, 600, 1.0f);
    Mouse mouse(nullptr);

    SUBCASE("children outlive reparenting cycles")
    {
        Node3d* parent = new Node3d();
        Node3d* child = new Node3d();
        Node3d* grandchild = new Node3d();

        parent->addChild(child);
        child->addChild(grandchild);

        CHECK(child->getParent() == parent);
        CHECK(grandchild->getParent() == child);
        CHECK(parent->getChildCount() == 1);
        CHECK(parent->getChild(0) == child);
        CHECK(parent->getScene() == nullptr);
        CHECK(child->getScene() == nullptr);
        CHECK(grandchild->getScene() == nullptr);

        child->addChild(parent);
        CHECK(child->getParent() == parent);
        CHECK(parent->getParent() == nullptr);

        delete parent;
    }

    SUBCASE("a scene picks up and lets go of a whole branch")
    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* wrapper = new Node3d();
        RigidBody* body = makeBody(glm::vec2(1.0f, 0.0f));
        Button* button = makeButton(glm::vec2(0.2f, 0.0f));
        wrapper->addChild(body);
        wrapper->addChild(button);

        CHECK(wrapper->getScene() == nullptr);
        CHECK(body->getScene() == nullptr);
        CHECK(button->getScene() == nullptr);
        CHECK(scene.getRigidBodyCount() == 0);
        CHECK(scene.getButtonCount() == 0);

        scene.addNode(wrapper);

        CHECK(wrapper->getScene() == &scene);
        CHECK(body->getScene() == &scene);
        CHECK(button->getScene() == &scene);
        CHECK(wrapper->getParent() != nullptr);
        CHECK(body->getParent() == wrapper);
        CHECK(button->getParent() == wrapper);
        CHECK(scene.getRigidBodyCount() == 1);
        CHECK(scene.getButtonCount() == 1);

        glm::vec3 positionBefore = body->getPosition();
        scene.update(0.016f, mouse);
        CHECK(body->getPosition().x > positionBefore.x);

        scene.removeNode(wrapper);

        CHECK(wrapper->getParent() == nullptr);
        CHECK(wrapper->getScene() == nullptr);
        CHECK(body->getScene() == nullptr);
        CHECK(button->getScene() == nullptr);
        CHECK(body->getParent() == wrapper);
        CHECK(button->getParent() == wrapper);
        CHECK(scene.getRigidBodyCount() == 0);
        CHECK(scene.getButtonCount() == 0);

        glm::vec3 frozen = body->getPosition();
        scene.update(0.016f, mouse);
        CHECK(body->getPosition() == frozen);

        delete wrapper;
    }

    SUBCASE("removeFromParent moves a branch to the scene root")
    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* wrapper = new Node3d();
        RigidBody* body = makeBody(glm::vec2(1.0f, 0.0f));
        Node3d* nested = new Node3d();
        wrapper->addChild(nested);
        nested->addChild(body);
        scene.addNode(wrapper);

        nested->removeFromParent();

        CHECK(nested->getParent() == wrapper->getParent());
        CHECK(nested->getScene() == &scene);
        CHECK(body->getScene() == &scene);
        CHECK(body->getParent() == nested);
        CHECK(wrapper->getChildCount() == 0);
        CHECK(scene.getRigidBodyCount() == 1);

        glm::vec3 positionBefore = body->getPosition();
        scene.update(0.016f, mouse);
        CHECK(body->getPosition().x > positionBefore.x);

        nested->removeFromParent();
        CHECK(nested->getParent() == wrapper->getParent());
        CHECK(nested->getScene() == &scene);
    }

    SUBCASE("moving between parents keeps children")
    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* a = new Node3d();
        Node3d* b = new Node3d();
        Node3d* moved = new Node3d();
        Node3d* keptChild = new Node3d();
        moved->addChild(keptChild);

        scene.addNode(a);
        scene.addNode(b);
        a->addChild(moved);

        CHECK(moved->getParent() == a);
        CHECK(moved->getScene() == &scene);
        CHECK(keptChild->getScene() == &scene);
        CHECK(keptChild->getParent() == moved);

        b->addChild(moved);

        CHECK(moved->getParent() == b);
        CHECK(moved->getScene() == &scene);
        CHECK(keptChild->getParent() == moved);
        CHECK(keptChild->getScene() == &scene);
        CHECK(a->getChildCount() == 0);
        CHECK(b->getChildCount() == 1);
    }

    SUBCASE("moving between scenes")
    {
        Scene sceneA;
        Scene sceneB;
        sceneA.setCamera(&camera);
        sceneB.setCamera(&camera);

        Node3d* fromA = new Node3d();
        RigidBody* body = makeBody(glm::vec2(1.0f, 0.0f));
        fromA->addChild(body);
        sceneA.addNode(fromA);

        Node3d* inB = new Node3d();
        sceneB.addNode(inB);

        CHECK(fromA->getScene() == &sceneA);
        CHECK(body->getScene() == &sceneA);
        CHECK(sceneA.getRigidBodyCount() == 1);
        CHECK(sceneB.getRigidBodyCount() == 0);

        inB->addChild(fromA);

        CHECK(fromA->getParent() == inB);
        CHECK(fromA->getScene() == &sceneB);
        CHECK(body->getScene() == &sceneB);
        CHECK(body->getParent() == fromA);
        CHECK(sceneA.getRigidBodyCount() == 0);
        CHECK(sceneB.getRigidBodyCount() == 1);

        glm::vec3 positionBefore = body->getPosition();
        sceneA.update(0.016f, mouse);
        CHECK(body->getPosition() == positionBefore);
        sceneB.update(0.016f, mouse);
        CHECK(body->getPosition().x > positionBefore.x);
    }

    SUBCASE("deleting a branch leaves its siblings")
    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* parent = new Node3d();
        Node3d* siblingKeep = new Node3d();
        Node3d* mid = new Node3d();
        RigidBody* doomed = makeBody(glm::vec2(0.0f));
        mid->addChild(doomed);
        parent->addChild(siblingKeep);
        parent->addChild(mid);
        scene.addNode(parent);

        CHECK(scene.getRigidBodyCount() == 1);
        CHECK(parent->getChildCount() == 2);

        delete mid;

        CHECK(parent->getScene() == &scene);
        CHECK(siblingKeep->getParent() == parent);
        CHECK(siblingKeep->getScene() == &scene);
        CHECK(parent->getChildCount() == 1);
        CHECK(parent->getChild(0) == siblingKeep);
        CHECK(scene.getRigidBodyCount() == 0);

        scene.update(0.016f, mouse);
        scene.draw();
    }
}

TEST_CASE("transforms")
{
    const glm::mat4 identity(1.0f);

    SUBCASE("scale, then rotate, then translate")
    {
        const glm::quat turn = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 model = computeModelMatrix(glm::vec3(1.0f, 2.0f, 3.0f), turn, glm::vec3(2.0f, 3.0f, 4.0f));
        CHECK(glm::vec3(model * glm::vec4(1.0f)) == near(glm::vec3(-2.0f, 4.0f, 7.0f)));
    }

    SUBCASE("matrix getters follow the tree")
    {
        Node2d* parent = new Node2d(glm::vec2(1.0f, 2.0f), 0.5f, glm::vec2(2.0f, 3.0f));
        Node2d* child = new Node2d({ .position = glm::vec2(0.5f, -1.0f), .radians = 0.25f });
        Node2d* grandchild = new Node2d({ .position = glm::vec2(0.1f, 0.2f), .radians = 0.3f });
        CHECK(child->getParentModelMatrix() == identity);

        child->addChild(grandchild);
        parent->addChild(child);
        parent->setPosition(glm::vec2(-1.0f, 0.5f));
        parent->setRadians(1.0f);

        CHECK(child->getParentModelMatrix() == parent->getModelMatrix());
        CHECK(child->getModelMatrix() == near(parent->getModelMatrix() * child->getLocalModelMatrix()));
        CHECK(grandchild->getModelMatrix() == near(child->getModelMatrix() * grandchild->getLocalModelMatrix()));
        CHECK(child->getInverseModelMatrix() * child->getModelMatrix() == near(identity));

        child->removeFromParent();
        CHECK(child->getParentModelMatrix() == identity);
        CHECK(child->getModelMatrix() == child->getLocalModelMatrix());
        CHECK(grandchild->getModelMatrix() == near(child->getModelMatrix() * grandchild->getLocalModelMatrix()));

        delete child;
        delete parent;
    }

    SUBCASE("defaults and setters keep the matrix in step with the transform")
    {
        Node2d node;
        CHECK(node.getModelMatrix() == identity);
        node.setPosition(glm::vec2(1.0f, 2.0f));
        node.setRadians(glm::radians(90.0f));
        node.setScale(glm::vec2(2.0f, 3.0f));
        // local (1, 1) scales to (2, 3), turns to (-3, 2), then moves by (1, 2)
        CHECK(glm::vec3(node.getModelMatrix() * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)) == near(glm::vec3(-2.0f, 4.0f, 0.0f)));

        Node3d node3;
        CHECK(node3.getModelMatrix() == identity);
        node3.setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
        node3.setRotation(glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)));
        node3.setScale(glm::vec3(2.0f, 3.0f, 4.0f));
        CHECK(glm::vec3(node3.getModelMatrix() * glm::vec4(1.0f)) == near(glm::vec3(-2.0f, 4.0f, 7.0f)));

        node3.setX(5.0f);
        node3.setY(6.0f);
        node3.setZ(7.0f);
        CHECK(node3.getPosition() == glm::vec3(5.0f, 6.0f, 7.0f));
        CHECK(node3.getX() == 5.0f);
        CHECK(node3.getY() == 6.0f);
        CHECK(node3.getZ() == 7.0f);
        CHECK(node3.getWorldPosition() == node3.getPosition());
    }

    SUBCASE("2d setters leave depth alone, 3d setters still work on a 2d node")
    {
        Node2d node;
        node.setLayer(4.0f);
        CHECK(node.getZ() == 4.0f);
        node.setZ(3.0f);
        CHECK(node.getLayer() == 3.0f);

        node.setPosition(glm::vec2(1.0f, 2.0f));
        CHECK(node.getPosition() == glm::vec3(1.0f, 2.0f, 3.0f));
        node.setWorldPosition(glm::vec2(5.0f, 6.0f));
        CHECK(node.getPosition() == glm::vec3(5.0f, 6.0f, 3.0f));
        node.setPosition(glm::vec3(7.0f, 8.0f, 9.0f));
        CHECK(node.getPosition() == glm::vec3(7.0f, 8.0f, 9.0f));

        node.setScale(glm::vec3(1.0f, 1.0f, 5.0f));
        node.setScale(glm::vec2(2.0f, 3.0f));
        CHECK(node.getScale() == glm::vec3(2.0f, 3.0f, 5.0f));

        const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
        node.setRotation(tilt);
        CHECK(node.getRotation() == tilt);

        // angles wrap to +-pi
        node.setRadians(0.7f);
        CHECK(node.getRadians() == near(0.7f));
        node.setRadians(0.7f + glm::two_pi<float>());
        CHECK(node.getRadians() == near(0.7f));
        node.setRadians(-3.0f);
        CHECK(node.getRadians() == near(-3.0f));
    }

    SUBCASE("layers add up through parents")
    {
        Node2d parent;
        parent.setLayer(2.0f);
        Node2d* child = new Node2d();
        child->setLayer(0.5f);
        parent.addChild(child);
        CHECK(child->getWorldPosition().z == near(2.5f));
        parent.setLayer(-1.0f);
        CHECK(child->getWorldPosition().z == near(-0.5f));
        CHECK(child->getLayer() == 0.5f);
    }

    SUBCASE("negative scales survive, on the node itself and through a parent")
    for (const glm::vec2& scale : { glm::vec2(2.0f, 3.0f), glm::vec2(-2.0f, 3.0f), glm::vec2(2.0f, -3.0f), glm::vec2(-2.0f, -3.0f) })
    {
        Node2d node(glm::vec2(1.0f, 2.0f), 0.5f, scale);
        CHECK(node.getWorldPosition() == near(node.getPosition()));
        CHECK(node.getWorldRadians() == near(0.5f));
        CHECK(node.getWorldScale() == near(glm::vec3(scale, 1.0f)));

        // uniform size, so the child has no shear
        Node2d parent(glm::vec2(1.0f, 2.0f), 0.5f, glm::sign(scale) * 2.0f);
        Node2d* child = new Node2d(glm::vec2(0.5f, 0.5f), 0.7f, scale);
        parent.addChild(child);
        checkWorldMatchesMatrix(*child);

        const glm::quat rotation = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));
        for (float z : { 1.0f, -1.0f })
        {
            const glm::vec3 scale3(scale, z);
            Node3d node3(glm::vec3(1.0f, 2.0f, 3.0f), rotation, scale3);
            CHECK(node3.getWorldRotation() == near(rotation));
            CHECK(node3.getWorldScale() == near(scale3));

            Node3d parent3(glm::vec3(1.0f), rotation, glm::sign(scale3) * 2.0f);
            Node3d* child3 = new Node3d(glm::vec3(0.5f), rotation, scale3);
            parent3.addChild(child3);
            checkWorldMatchesMatrix(*child3);

            child3->setWorldPosition(glm::vec3(3.0f, -2.0f, 1.0f));
            CHECK(child3->getWorldPosition() == near(glm::vec3(3.0f, -2.0f, 1.0f)));
        }
    }

    SUBCASE("a sheared child still reports a pure rotation along its x axis")
    {
        Node2d parent(glm::vec2(0.0f), 0.0f, glm::vec2(0.5f, 2.0f));
        Node2d* child = new Node2d({ .radians = 0.6f });
        parent.addChild(child);

        const glm::vec3 x(child->getModelMatrix()[0]);
        CHECK(child->getWorldRadians() == near(std::atan2(x.y, x.x)));
        CHECK(child->getWorldRotation() * glm::vec3(0.0f, 0.0f, 1.0f) == near(glm::vec3(0.0f, 0.0f, 1.0f)));
    }

    SUBCASE("a parent scaled to zero has no inverse, so the position is left alone")
    for (const glm::vec2& scale : { glm::vec2(0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(0.0f, 1.0f) })
    {
        Node2d parent(glm::vec2(0.0f), 0.0f, scale);
        Node2d* child = new Node2d({ .position = glm::vec2(1.0f, 2.0f), .radians = 0.5f });
        parent.addChild(child);
        child->setWorldPosition(glm::vec2(3.0f));
        child->setWorldPosition(glm::vec3(3.0f));
        CHECK(child->getPosition() == glm::vec3(1.0f, 2.0f, 0.0f));
        CHECK(glm::length(child->getWorldRotation()) == near(1.0f));
    }

    SUBCASE("a spinning body keeps its tilt")
    {
        RigidBody body(glm::vec2(0.0f), 0.2f, glm::vec2(1.0f), nullptr, nullptr, nullptr, Collider2D::box(1.0f, 1.0f), 1.0f, glm::vec2(1.0f, 2.0f), 3.0f);
        body.setLayer(5.0f);
        body.update(0.1f);
        CHECK(body.getPosition() == near(glm::vec3(0.1f, 0.2f, 5.0f)));
        CHECK(body.getRadians() == near(0.5f));

        const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
        body.setRotation(tilt);
        body.update(0.1f);
        CHECK(body.getRotation() == near(glm::angleAxis(0.3f, glm::vec3(0.0f, 0.0f, 1.0f)) * tilt));
    }

    SUBCASE("dragging under a transformed parent follows the mouse, does not spin and keeps its layer")
    {
        Scene scene;
        Node2d* parent = new Node2d(glm::vec2(1.0f, 0.5f), 0.5f, glm::vec2(0.5f, 2.0f));
        parent->setLayer(1.0f);
        Drag* drag = new Drag(glm::vec2(0.2f, 0.1f), 0.3f, glm::vec2(0.1f), nullptr, nullptr, nullptr, Collider2D::box(1.0f, 1.0f));
        drag->setLayer(0.7f);
        parent->addChild(drag);
        scene.addNode(parent);
        scene.setSelectedDrag(drag);

        const glm::quat rotation = drag->getRotation();
        const glm::vec3 start = drag->getWorldPosition();
        for (int i = 0; i < 10; ++i)
        {
            const glm::vec2 offset = static_cast<float>(i) * glm::vec2(0.1f, -0.05f);
            drag->updateButton(0.016f, glm::vec2(start) + offset, false, true, false);
            CHECK(drag->getWorldPosition() == near(start + glm::vec3(offset, 0.0f)));
        }
        CHECK(drag->getRotation() == rotation);
        CHECK(drag->getLayer() == 0.7f);
    }
}

TEST_CASE("textbox follows its parent")
{
    TestApp app;
    FontServer::loadFont("arial", "resources/font/Arial.ttf", 32.0f);
    const TextContent content{ FontServer::getFont("arial"), { { "hi", TextStyle{ 0.1f } } } };

    Node2d parent(glm::vec2(1.0f, 2.0f), glm::radians(90.0f), glm::vec2(2.0f, 3.0f));
    parent.setLayer(1.0f);
    TestTextbox* textbox = new TestTextbox(
        content, glm::vec2(0.5f, 0.0f), 0.0f, glm::vec2(1.0f, 0.5f), glm::vec2(-1.0f), glm::vec2(0.0f),
        TextLayout::Wrap::NONE, TextLayout::Alignment::CENTER, glm::bvec2(true), TextLayout::Alignment::TOP_LEFT, TestApp::white(), nullptr);
    textbox->setLayer(0.5f);
    parent.addChild(textbox);
    CHECK(textbox->getSize() == glm::vec2(1.0f, 0.5f));

    // the unit mesh spans +-0.5, the top left corner sits on the position
    const glm::mat4 matrix = textbox->getTextboxModelMatrix();
    CHECK(glm::vec3(matrix * glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f)) == near(glm::vec3(1.0f, 3.0f, 1.5f)));
    CHECK(glm::vec3(matrix * glm::vec4(0.5f, -0.5f, 0.0f, 1.0f)) == near(glm::vec3(2.5f, 5.0f, 1.5f)));

    // a tilt reaches the text as well
    textbox->setRotation(glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)));
    CHECK(glm::vec3(glm::normalize(textbox->getTextboxModelMatrix()[0])) == near(glm::vec3(0.0f, 0.0f, -1.0f)));
}

TEST_CASE("a child is drawn turning with its parent")
{
    const glm::vec4 blue(0.0f, 0.0f, 1.0f, 1.0f);
    const glm::vec4 orange(1.0f, 0.6f, 0.2f, 1.0f);

    TestApp app;
    Model2d* parent = new Model2d({
        .scale = glm::vec2(0.2f),
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .color = blue,
    });
    parent->addChild(new Model2d({
        .position = glm::vec2(2.0f, 0.0f),
        .scale = glm::vec2(0.5f),
        .layer = 1.0f,
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .color = orange,
    }));
    app.scene.addNode(parent);

    // a quarter turn each second
    app.onFrame = [&](float dt) { parent->setRadians(parent->getRadians() + glm::half_pi<float>() * dt); };

    CHECK(app.pixel(glm::vec2(0.4f, 0.0f)) == near(orange, 0.01f));
    app.stepTo(1.0f);
    CHECK(app.pixel(glm::vec2(0.0f, 0.4f)) == near(orange, 0.01f));
    CHECK(app.pixel(glm::vec2(0.4f, 0.0f)) == near(glm::vec4(0.12f, 0.12f, 0.14f, 1.0f), 0.01f));
    CHECK(app.pixel(glm::vec2(0.0f, 0.0f)) == near(blue, 0.01f));
}
