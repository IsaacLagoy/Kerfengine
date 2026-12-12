#include <kerf/kerf.h>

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

RigidBody* makeBody(Mesh* mesh, Material* material, const glm::vec3& pose, const glm::vec3& velocity)
{
    return new RigidBody(
        pose,
        glm::vec2(0.1f, 0.1f),
        mesh,
        material,
        nullptr,
        Collider2D::box(1.0f, 1.0f),
        1.0f,
        velocity
    );
}

Button* makeButton(Mesh* mesh, Material* material, const glm::vec3& pose)
{
    return new Button(
        pose,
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
        Node* parent = new Node();
        Node* child = new Node();
        Node* grandchild = new Node();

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

        Node* wrapper = new Node();
        RigidBody* body = makeBody(quad, solid, glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        Button* button = makeButton(quad, solid, glm::vec3(0.2f, 0.0f, 0.0f));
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

        glm::vec3 poseBefore = body->getPose();
        scene.update(0.016f, mouse);
        CHECK(body->getPose().x > poseBefore.x);

        scene.removeNode(wrapper);

        CHECK(wrapper->getParent() == nullptr);
        CHECK(wrapper->getScene() == nullptr);
        CHECK(body->getScene() == nullptr);
        CHECK(button->getScene() == nullptr);
        CHECK(body->getParent() == wrapper);
        CHECK(button->getParent() == wrapper);
        CHECK(scene.getRigidBodyCount() == 0);
        CHECK(scene.getButtonCount() == 0);

        glm::vec3 frozen = body->getPose();
        scene.update(0.016f, mouse);
        CHECK(body->getPose() == frozen);

        delete wrapper;
    }

    {
        Scene scene;
        scene.setCamera(&camera);

        Node* wrapper = new Node();
        RigidBody* body = makeBody(quad, solid, glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        Node* nested = new Node();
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

        glm::vec3 poseBefore = body->getPose();
        scene.update(0.016f, mouse);
        CHECK(body->getPose().x > poseBefore.x);

        nested->removeFromParent();
        CHECK(nested->getParent() == wrapper->getParent());
        CHECK(nested->getScene() == &scene);
    }

    {
        Scene scene;
        scene.setCamera(&camera);

        Node* a = new Node();
        Node* b = new Node();
        Node* moved = new Node();
        Node* keptChild = new Node();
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

        Node* fromA = new Node();
        RigidBody* body = makeBody(quad, solid, glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        fromA->addChild(body);
        sceneA.addNode(fromA);

        Node* inB = new Node();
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

        glm::vec3 poseBefore = body->getPose();
        sceneA.update(0.016f, mouse);
        CHECK(body->getPose() == poseBefore);
        sceneB.update(0.016f, mouse);
        CHECK(body->getPose().x > poseBefore.x);
    }

    {
        Scene scene;
        scene.setCamera(&camera);

        Node* parent = new Node();
        Node* siblingKeep = new Node();
        Node* mid = new Node();
        RigidBody* doomed = makeBody(quad, solid, glm::vec3(0.0f), glm::vec3(0.0f));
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

// world pose and scale should rebuild the model matrix
bool worldMatchesMatrix(const Node2d& node)
{
    return isNear(Node2d::computeModelMatrix(node.getWorldPose(), node.getWorldScale()), node.getModelMatrix());
}

bool worldMatchesMatrix(const Node3d& node)
{
    return isNear(
        Node3d::computeModelMatrix(node.getWorldPosition(), node.getWorldRotation(), node.getWorldScale()),
        node.getModelMatrix());
}

void runTransformChecks(Mesh* quad, Material* solid)
{
    const glm::mat4 identity(1.0f);

    // matrix getters follow the tree
    {
        Node2d* parent = new Node2d(glm::vec3(1.0f, 2.0f, 0.5f), glm::vec2(2.0f, 3.0f));
        Node2d* child = new Node2d(glm::vec3(0.5f, -1.0f, 0.25f));
        Node2d* grandchild = new Node2d(glm::vec3(0.1f, 0.2f, 0.3f));
        CHECK(child->getParentModelMatrix() == identity);

        child->addChild(grandchild);
        parent->addChild(child);
        parent->setPose(glm::vec3(-1.0f, 0.5f, 1.0f));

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
        node.setPose(glm::vec3(1.0f, 2.0f, glm::radians(90.0f)));
        node.setScale(glm::vec2(2.0f, 3.0f));
        // local (1, 1) scales to (2, 3), turns to (-3, 2), then moves by (1, 2)
        CHECK(glm::distance(glm::vec2(node.getModelMatrix() * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)), glm::vec2(-2.0f, 4.0f)) < 1e-4f);

        Node3d node3;
        CHECK(node3.getModelMatrix() == identity);
        node3.setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
        node3.setRotation(glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)));
        node3.setScale(glm::vec3(2.0f, 3.0f, 4.0f));
        CHECK(glm::distance(glm::vec3(node3.getModelMatrix() * glm::vec4(1.0f)), glm::vec3(-2.0f, 4.0f, 7.0f)) < 1e-4f);
    }

    // negative scales survive, on the node itself and through a parent
    for (const glm::vec2& scale : { glm::vec2(2.0f, 3.0f), glm::vec2(-2.0f, 3.0f), glm::vec2(2.0f, -3.0f), glm::vec2(-2.0f, -3.0f) })
    {
        Node2d node(glm::vec3(1.0f, 2.0f, 0.5f), scale);
        CHECK(glm::distance(node.getWorldPose(), node.getPose()) < 1e-4f);
        CHECK(glm::distance(node.getWorldScale(), scale) < 1e-4f);

        // uniform size, so the child has no shear
        Node2d parent(glm::vec3(1.0f, 2.0f, 0.5f), glm::sign(scale) * 2.0f);
        Node2d* child = new Node2d(glm::vec3(0.5f, 0.5f, 0.7f), scale);
        parent.addChild(child);
        CHECK(worldMatchesMatrix(*child));

        const glm::quat rotation = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));
        for (float z : { 1.0f, -1.0f })
        {
            const glm::vec3 scale3(scale, z);
            Node3d node3(glm::vec3(1.0f, 2.0f, 3.0f), rotation, scale3);
            CHECK(glm::abs(glm::dot(node3.getWorldRotation(), rotation)) > 0.9999f);
            CHECK(glm::distance(node3.getWorldScale(), scale3) < 1e-4f);

            Node3d parent3(glm::vec3(1.0f), rotation, glm::sign(scale3) * 2.0f);
            Node3d* child3 = new Node3d(glm::vec3(0.5f), rotation, scale3);
            parent3.addChild(child3);
            CHECK(worldMatchesMatrix(*child3));
        }
    }

    // a parent scaled to zero has no inverse, so the pose is left alone
    {
        Node2d parent(glm::vec3(0.0f), glm::vec2(0.0f));
        Node2d* child = new Node2d(glm::vec3(1.0f, 2.0f, 0.5f));
        parent.addChild(child);
        child->setWorldPosition(glm::vec2(3.0f));
        CHECK(child->getPose() == glm::vec3(1.0f, 2.0f, 0.5f));
    }

    // dragging under a transformed parent follows the mouse and does not spin
    {
        Scene scene;
        Node2d* parent = new Node2d(glm::vec3(1.0f, 0.5f, 0.5f), glm::vec2(0.5f, 2.0f));
        Drag* drag = new Drag(glm::vec3(0.2f, 0.1f, 0.3f), glm::vec2(0.1f), quad, solid, nullptr, Collider2D::box(1.0f, 1.0f));
        parent->addChild(drag);
        scene.addNode(parent);
        scene.setSelectedDrag(drag);

        const glm::vec3 start = drag->getWorldPose();
        for (int i = 0; i < 10; ++i)
        {
            const glm::vec2 offset = static_cast<float>(i) * glm::vec2(0.1f, -0.05f);
            drag->updateButton(0.016f, glm::vec2(start) + offset, false, true, false);
            CHECK(glm::distance(drag->getWorldPose(), start + glm::vec3(offset, 0.0f)) < 1e-4f);
        }
        CHECK(drag->getPose().z == 0.3f);
    }

    std::cout << "transform checks passed" << std::endl;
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

    Model* parent = new Model(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec2(0.35f, 0.35f), quad, &solid, nullptr);
    parent->setColor(glm::vec4(0.35f, 0.55f, 0.85f, 1.0f));
    parent->setLayer(0.0f);

    Model* child = new Model(glm::vec3(0.7f, 0.0f, 0.0f), glm::vec2(0.18f, 0.18f), quad, &solid, nullptr);
    child->setColor(glm::vec4(0.90f, 0.45f, 0.25f, 1.0f));
    child->setLayer(1.0f);
    parent->addChild(child);

    scene.addNode(parent);
    engine.setScene(&scene);

    while (!engine.shouldClose())
    {
        glm::vec3 pose = parent->getPose();
        pose.z += 0.02f;
        parent->setPose(pose);

        engine.update();
        engine.scenePass(sceneColor);
        engine.present(sceneColor);
    }

    return 0;
}
