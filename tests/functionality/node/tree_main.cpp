#include <kerf/kerf.h>
#include <kerf/shared/Math.h>

#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace kerf;

#define CHECK(cond)                                                                 \
    do                                                                              \
    {                                                                               \
        if (!(cond))                                                                \
        {                                                                           \
            std::cerr << "CHECK failed: " #cond " (" << __FILE__ << ":" << __LINE__ \
                      << ")" << std::endl;                                          \
            std::abort();                                                           \
        }                                                                           \
    } while (0)

namespace {

RigidBody* makeBody(Mesh* mesh, Material* material, const glm::vec2& velocity)
{
    return new RigidBody(
        glm::vec2(0.0f),
        0.0f,
        glm::vec2(0.1f, 0.1f),
        mesh,
        material,
        nullptr,
        Collider2D::box(1.0f, 1.0f),
        1.0f,
        velocity,
        0.0f
    );
}

Button* makeButton(Mesh* mesh, Material* material, const glm::vec2& position)
{
    return new Button(
        position,
        0.0f,
        glm::vec2(0.1f, 0.1f),
        mesh,
        material,
        nullptr,
        Collider2D::box(1.0f, 1.0f)
    );
}

void runHierarchyChecks(Engine& engine, Mesh* quad, Material* solid)
{
    Camera camera(800, 600, 1.0f);
    Mouse& mouse = engine.getMouse();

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

    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* wrapper = new Node3d();
        RigidBody* body = makeBody(quad, solid, glm::vec2(1.0f, 0.0f));
        Button* button = makeButton(quad, solid, glm::vec2(0.2f, 0.0f));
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

    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* wrapper = new Node3d();
        RigidBody* body = makeBody(quad, solid, glm::vec2(1.0f, 0.0f));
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

    {
        Scene sceneA;
        Scene sceneB;
        sceneA.setCamera(&camera);
        sceneB.setCamera(&camera);

        Node3d* fromA = new Node3d();
        RigidBody* body = makeBody(quad, solid, glm::vec2(1.0f, 0.0f));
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

    {
        Scene scene;
        scene.setCamera(&camera);

        Node3d* parent = new Node3d();
        Node3d* siblingKeep = new Node3d();
        Node3d* mid = new Node3d();
        RigidBody* doomed = makeBody(quad, solid, glm::vec2(0.0f));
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

    std::cout << "tree hierarchy checks passed" << std::endl;
}

bool isNear(const glm::mat4& a, const glm::mat4& b)
{
    for (int i = 0; i < 4; ++i)
    {
        if (glm::any(glm::greaterThan(glm::abs(a[i] - b[i]), glm::vec4(1e-4f))))
        {
            return false;
        }
    }
    return true;
}

// world position, rotation and scale should rebuild the model matrix
bool worldMatchesMatrix(const Node3d& node)
{
    return isNear(
        computeModelMatrix(node.getWorldPosition(), node.getWorldRotation(), node.getWorldScale()),
        node.getModelMatrix());
}

bool isNear(float a, float b)
{
    return glm::abs(a - b) < 1e-4f;
}

bool isNear(const glm::vec3& a, const glm::vec3& b)
{
    return glm::distance(a, b) < 1e-4f;
}

// same turn, q and -q are equal rotations
bool isNear(const glm::quat& a, const glm::quat& b)
{
    return glm::abs(glm::dot(a, b)) > 0.9999f;
}

void runTransformChecks(Mesh* quad, Material* solid)
{
    const glm::mat4 identity(1.0f);

    // scale, then rotate, then translate
    {
        const glm::quat turn = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 model = computeModelMatrix(glm::vec3(1.0f, 2.0f, 3.0f), turn, glm::vec3(2.0f, 3.0f, 4.0f));
        CHECK(isNear(glm::vec3(model * glm::vec4(1.0f)), glm::vec3(-2.0f, 4.0f, 7.0f)));
    }

    // matrix getters follow the tree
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
        CHECK(isNear(child->getModelMatrix(), parent->getModelMatrix() * child->getLocalModelMatrix()));
        CHECK(isNear(grandchild->getModelMatrix(), child->getModelMatrix() * grandchild->getLocalModelMatrix()));
        CHECK(isNear(child->getInverseModelMatrix() * child->getModelMatrix(), identity));

        child->removeFromParent();
        CHECK(child->getParentModelMatrix() == identity);
        CHECK(child->getModelMatrix() == child->getLocalModelMatrix());
        CHECK(isNear(grandchild->getModelMatrix(), child->getModelMatrix() * grandchild->getLocalModelMatrix()));

        delete child;
        delete parent;
    }

    // defaults and setters keep the matrix in step with the transform
    {
        Node2d node;
        CHECK(node.getModelMatrix() == identity);
        node.setPosition(glm::vec2(1.0f, 2.0f));
        node.setRadians(glm::radians(90.0f));
        node.setScale(glm::vec2(2.0f, 3.0f));
        // local (1, 1) scales to (2, 3), turns to (-3, 2), then moves by (1, 2)
        CHECK(isNear(glm::vec3(node.getModelMatrix() * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)), glm::vec3(-2.0f, 4.0f, 0.0f)));

        Node3d node3;
        CHECK(node3.getModelMatrix() == identity);
        node3.setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
        node3.setRotation(glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)));
        node3.setScale(glm::vec3(2.0f, 3.0f, 4.0f));
        CHECK(isNear(glm::vec3(node3.getModelMatrix() * glm::vec4(1.0f)), glm::vec3(-2.0f, 4.0f, 7.0f)));

        node3.setX(5.0f);
        node3.setY(6.0f);
        node3.setZ(7.0f);
        CHECK(node3.getPosition() == glm::vec3(5.0f, 6.0f, 7.0f));
        CHECK(node3.getX() == 5.0f && node3.getY() == 6.0f && node3.getZ() == 7.0f);
        CHECK(node3.getWorldPosition() == node3.getPosition());
    }

    // 2d setters leave depth alone, 3d setters still work on a 2d node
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
        CHECK(isNear(node.getRadians(), 0.7f));
        node.setRadians(0.7f + glm::two_pi<float>());
        CHECK(isNear(node.getRadians(), 0.7f));
        node.setRadians(-3.0f);
        CHECK(isNear(node.getRadians(), -3.0f));
    }

    // layers add up through parents
    {
        Node2d parent;
        parent.setLayer(2.0f);
        Node2d* child = new Node2d();
        child->setLayer(0.5f);
        parent.addChild(child);
        CHECK(isNear(child->getWorldPosition().z, 2.5f));
        parent.setLayer(-1.0f);
        CHECK(isNear(child->getWorldPosition().z, -0.5f));
        CHECK(child->getLayer() == 0.5f);
    }

    // negative scales survive, on the node itself and through a parent
    for (const glm::vec2& scale : { glm::vec2(2.0f, 3.0f), glm::vec2(-2.0f, 3.0f), glm::vec2(2.0f, -3.0f), glm::vec2(-2.0f, -3.0f) })
    {
        Node2d node(glm::vec2(1.0f, 2.0f), 0.5f, scale);
        CHECK(isNear(node.getWorldPosition(), node.getPosition()));
        CHECK(isNear(node.getWorldRadians(), 0.5f));
        CHECK(isNear(node.getWorldScale(), glm::vec3(scale, 1.0f)));

        // uniform size, so the child has no shear
        Node2d parent(glm::vec2(1.0f, 2.0f), 0.5f, glm::sign(scale) * 2.0f);
        Node2d* child = new Node2d(glm::vec2(0.5f, 0.5f), 0.7f, scale);
        parent.addChild(child);
        CHECK(worldMatchesMatrix(*child));

        const glm::quat rotation = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));
        for (float z : { 1.0f, -1.0f })
        {
            const glm::vec3 scale3(scale, z);
            Node3d node3(glm::vec3(1.0f, 2.0f, 3.0f), rotation, scale3);
            CHECK(isNear(node3.getWorldRotation(), rotation));
            CHECK(isNear(node3.getWorldScale(), scale3));

            Node3d parent3(glm::vec3(1.0f), rotation, glm::sign(scale3) * 2.0f);
            Node3d* child3 = new Node3d(glm::vec3(0.5f), rotation, scale3);
            parent3.addChild(child3);
            CHECK(worldMatchesMatrix(*child3));

            child3->setWorldPosition(glm::vec3(3.0f, -2.0f, 1.0f));
            CHECK(isNear(child3->getWorldPosition(), glm::vec3(3.0f, -2.0f, 1.0f)));
        }
    }

    // a sheared child still reports a pure rotation along its x axis
    {
        Node2d parent(glm::vec2(0.0f), 0.0f, glm::vec2(0.5f, 2.0f));
        Node2d* child = new Node2d({ .radians = 0.6f });
        parent.addChild(child);

        const glm::vec3 x(child->getModelMatrix()[0]);
        CHECK(isNear(child->getWorldRadians(), std::atan2(x.y, x.x)));
        CHECK(isNear(child->getWorldRotation() * glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, 0.0f, 1.0f)));
    }

    // a parent scaled to zero has no inverse, so the position is left alone
    for (const glm::vec2& scale : { glm::vec2(0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(0.0f, 1.0f) })
    {
        Node2d parent(glm::vec2(0.0f), 0.0f, scale);
        Node2d* child = new Node2d({ .position = glm::vec2(1.0f, 2.0f), .radians = 0.5f });
        parent.addChild(child);
        child->setWorldPosition(glm::vec2(3.0f));
        child->setWorldPosition(glm::vec3(3.0f));
        CHECK(child->getPosition() == glm::vec3(1.0f, 2.0f, 0.0f));
        CHECK(isNear(glm::length(child->getWorldRotation()), 1.0f));
    }

    // a spinning body keeps its tilt
    {
        RigidBody body(glm::vec2(0.0f), 0.2f, glm::vec2(1.0f), quad, solid, nullptr, Collider2D::box(1.0f, 1.0f), 1.0f, glm::vec2(1.0f, 2.0f), 3.0f);
        body.setLayer(5.0f);
        body.update(0.1f);
        CHECK(isNear(body.getPosition(), glm::vec3(0.1f, 0.2f, 5.0f)));
        CHECK(isNear(body.getRadians(), 0.5f));

        const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
        body.setRotation(tilt);
        body.update(0.1f);
        CHECK(isNear(body.getRotation(), glm::angleAxis(0.3f, glm::vec3(0.0f, 0.0f, 1.0f)) * tilt));
    }

    // dragging under a transformed parent follows the mouse, does not spin and keeps its layer
    {
        Scene scene;
        Node2d* parent = new Node2d(glm::vec2(1.0f, 0.5f), 0.5f, glm::vec2(0.5f, 2.0f));
        parent->setLayer(1.0f);
        Drag* drag = new Drag(glm::vec2(0.2f, 0.1f), 0.3f, glm::vec2(0.1f), quad, solid, nullptr, Collider2D::box(1.0f, 1.0f));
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
            CHECK(isNear(drag->getWorldPosition(), start + glm::vec3(offset, 0.0f)));
        }
        CHECK(drag->getRotation() == rotation);
        CHECK(drag->getLayer() == 0.7f);
    }

    std::cout << "transform checks passed" << std::endl;
}

// exposes the matrix the background is drawn with
class TestTextbox : public Textbox {
public:
    using Textbox::Textbox;
    using Textbox::getTextboxModelMatrix;
};

void runTextboxChecks(Material* solid)
{
    FontServer::loadFont("arial", "resources/font/Arial.ttf", 32.0f);
    const TextContent content{ FontServer::getFont("arial"), { { "hi", TextStyle{ 0.1f } } } };

    Node2d parent(glm::vec2(1.0f, 2.0f), glm::radians(90.0f), glm::vec2(2.0f, 3.0f));
    parent.setLayer(1.0f);
    TestTextbox* textbox = new TestTextbox(
        content, glm::vec2(0.5f, 0.0f), 0.0f, glm::vec2(1.0f, 0.5f), glm::vec2(-1.0f), glm::vec2(0.0f),
        TextLayout::Wrap::NONE, TextLayout::Alignment::CENTER, glm::bvec2(true), TextLayout::Alignment::TOP_LEFT, solid, nullptr);
    textbox->setLayer(0.5f);
    parent.addChild(textbox);
    CHECK(textbox->getSize() == glm::vec2(1.0f, 0.5f));

    // the unit mesh spans +-0.5, the top left corner sits on the position
    const glm::mat4 matrix = textbox->getTextboxModelMatrix();
    CHECK(isNear(glm::vec3(matrix * glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f)), glm::vec3(1.0f, 3.0f, 1.5f)));
    CHECK(isNear(glm::vec3(matrix * glm::vec4(0.5f, -0.5f, 0.0f, 1.0f)), glm::vec3(2.5f, 5.0f, 1.5f)));

    // a tilt reaches the text as well
    textbox->setRotation(glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)));
    CHECK(isNear(glm::vec3(glm::normalize(textbox->getTextboxModelMatrix()[0])), glm::vec3(0.0f, 0.0f, -1.0f)));

    std::cout << "textbox checks passed" << std::endl;
}

} // namespace

int main()
{
    const int width = 800;
    const int height = 600;
    Engine engine(width, height);
    const Target sceneColor(TargetSize::fromScale(1.0f), Format::RGBA8, Filter::Linear, "uColor");

    Camera camera(width, height, 1.0f);
    Scene scene;
    scene.setCamera(&camera);

    ObjServer::loadMesh("quad", "resources/mesh/quad.obj");
    Mesh* quad = ObjServer::getMesh("quad");

    Texture* white = TextureServer::getTexture("white");
    Material solid(white);

    runHierarchyChecks(engine, quad, &solid);
    runTransformChecks(quad, &solid);
    runTextboxChecks(&solid);

    Model2d* parent = new Model2d(glm::vec2(0.0f, 0.0f), 0.0f, glm::vec2(0.35f, 0.35f), quad, &solid, nullptr);
    parent->setColor(glm::vec4(0.35f, 0.55f, 0.85f, 1.0f));
    parent->setLayer(0.0f);

    Model2d* child = new Model2d(glm::vec2(0.7f, 0.0f), 0.0f, glm::vec2(0.18f, 0.18f), quad, &solid, nullptr);
    child->setColor(glm::vec4(0.90f, 0.45f, 0.25f, 1.0f));
    child->setLayer(1.0f);
    parent->addChild(child);

    scene.addNode(parent);
    engine.setScene(&scene);

    while (!engine.shouldClose())
    {
        parent->setRadians(parent->getRadians() + 0.02f);

        engine.update();
        engine.scenePass(sceneColor);
        engine.present(sceneColor);
    }

    return 0;
}
