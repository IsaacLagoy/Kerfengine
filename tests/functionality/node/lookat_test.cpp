#include "Harness.h"

#include <limits>
#include <vector>

using namespace kerf;
using namespace kerf::test;

namespace {

const glm::vec3 X_AXIS(1.0f, 0.0f, 0.0f);
const glm::vec3 Y_AXIS(0.0f, 1.0f, 0.0f);
const glm::vec3 Z_AXIS(0.0f, 0.0f, 1.0f);
const glm::quat TILT = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));

// plain, turned, sheared and mirrored
const std::vector<Node3d::Params> PARENTS = {
    {},
    { .position = glm::vec3(1.0f, -2.0f, 0.5f), .rotation = TILT, .scale = glm::vec3(2.0f) },
    { .position = glm::vec3(1.0f, -2.0f, 0.5f), .rotation = TILT, .scale = glm::vec3(0.5f, 2.0f, 3.0f) },
    { .rotation = TILT, .scale = glm::vec3(-1.0f, 1.0f, 1.0f) },
    { .rotation = TILT, .scale = glm::vec3(2.0f, -0.5f, 1.0f) },
};

// where a local direction points in the world, without the node's own scale
glm::vec3 worldDirection(const Node3d& node, const glm::vec3& axis)
{
    return glm::normalize(glm::mat3(node.getParentModelMatrix()) * (node.getRotation() * axis));
}

glm::vec3 directionTo(const Node3d& node, const glm::vec3& target)
{
    return glm::normalize(target - node.getWorldPosition());
}

glm::vec3 fromAngle(float angle)
{
    return glm::vec3(glm::cos(angle), glm::sin(angle), 0.0f);
}

} // namespace

TEST_CASE("lookat3d points the axis at the target")
{
    const std::vector<glm::vec3> axes = { -Z_AXIS, Z_AXIS, X_AXIS, Y_AXIS, -Y_AXIS, glm::vec3(1.0f, -2.0f, 0.5f) };
    const std::vector<glm::vec3> targets = {
        glm::vec3(3.0f, 2.0f, 1.0f), glm::vec3(-40.0f, 3.0f, 7.0f), glm::vec3(0.1f, -5.0f, 0.2f), glm::vec3(0.0f, 0.0f, 9.0f)
    };

    for (std::size_t i = 0; i < PARENTS.size(); ++i)
    {
        CAPTURE(i);
        Node3d parent(PARENTS[i]);
        Node3d* node = new Node3d(glm::vec3(0.5f, 0.3f, -0.2f), TILT, glm::vec3(-1.0f, 2.0f, 3.0f));
        parent.addChild(node);
        const glm::vec3 position = node->getPosition();

        for (const glm::vec3& axis : axes)
        {
            for (const glm::vec3& target : targets)
            {
                CAPTURE(axis);
                CAPTURE(target);
                node->lookat3d(target, axis);
                CHECK(worldDirection(*node, glm::normalize(axis)) == near(directionTo(*node, target), 1e-3f));
                CHECK(glm::length(node->getRotation()) == near(1.0f));
            }
        }

        CHECK(node->getPosition() == position);
        CHECK(node->getScale() == glm::vec3(-1.0f, 2.0f, 3.0f));
    }
}

TEST_CASE("lookat3d defaults to -z and stays upright")
{
    Node3d node;
    node.lookat3d(glm::vec3(0.0f, 0.0f, -5.0f));
    CHECK(node.getRotation() == near(glm::quat(1.0f, 0.0f, 0.0f, 0.0f), 1e-6f));
    node.lookat3d(glm::vec3(5.0f, 0.0f, 0.0f));
    CHECK(node.getRotation() == near(glm::angleAxis(glm::radians(-90.0f), Y_AXIS), 1e-6f));

    // circling a target does not build up a roll, whatever the parent
    for (std::size_t i = 0; i < PARENTS.size(); ++i)
    {
        CAPTURE(i);
        Node3d parent(PARENTS[i]);
        Node3d* child = new Node3d({ .rotation = TILT });
        parent.addChild(child);
        for (int step = 0; step <= 12; ++step)
        {
            const glm::vec3 offset = fromAngle(glm::radians(30.0f) * static_cast<float>(step));
            child->setWorldPosition(glm::vec3(offset.x, 1.0f, offset.y) * 3.0f);
            child->lookat3d(glm::vec3(0.0f));

            // the y axis stays above the target line, without leaning to a side
            const glm::vec3 forward = directionTo(*child, glm::vec3(0.0f));
            const glm::vec3 up = worldDirection(*child, Y_AXIS);
            CHECK(glm::dot(up, glm::normalize(glm::cross(forward, Y_AXIS))) == near(0.0f, 1e-3f));
            CHECK(glm::dot(up, Y_AXIS - glm::dot(Y_AXIS, forward) * forward) > 0.0f);
        }
    }
}

TEST_CASE("lookat3d takes the shortest way when nothing can be upright")
{
    // straight up and down keep the x axis
    for (float y : { 4.0f, -4.0f })
    {
        Node3d node;
        node.lookat3d(glm::vec3(0.0f, y, 0.0f));
        CHECK(worldDirection(node, -Z_AXIS) == near(glm::vec3(0.0f, glm::sign(y), 0.0f)));
        CHECK(worldDirection(node, X_AXIS) == near(X_AXIS));
    }

    // an axis that already points there is left alone, the opposite one makes a half turn
    Node3d node({ .rotation = glm::angleAxis(0.5f, Y_AXIS) });
    node.lookat3d(glm::vec3(0.0f, 3.0f, 0.0f), Y_AXIS);
    CHECK(node.getRotation() == near(glm::angleAxis(0.5f, Y_AXIS), 1e-6f));
    node.lookat3d(glm::vec3(0.0f, -3.0f, 0.0f), Y_AXIS);
    CHECK(worldDirection(node, Y_AXIS) == near(-Y_AXIS));
}

TEST_CASE("lookat2d points the angle at the target")
{
    for (std::size_t i = 0; i < PARENTS.size(); ++i)
    {
        CAPTURE(i);
        Node3d parent(PARENTS[i]);
        Node2d* node = new Node2d({ .position = glm::vec2(0.5f, 0.3f), .radians = 2.0f, .scale = glm::vec2(-1.0f, 2.0f), .layer = 0.7f });
        parent.addChild(node);

        for (float angle : { 0.0f, glm::radians(90.0f), -2.5f, 7.0f })
        {
            for (const glm::vec2& target : { glm::vec2(3.0f, 2.0f), glm::vec2(-4.0f, 0.1f), glm::vec2(0.2f, -9.0f) })
            {
                CAPTURE(angle);
                CAPTURE(target);
                node->lookat2d(target, angle);

                // seen along z, a tilted parent also moves the direction in depth
                const glm::vec2 direction(worldDirection(*node, fromAngle(angle)));
                CHECK(glm::normalize(direction) == near(glm::normalize(target - glm::vec2(node->getWorldPosition())), 1e-3f));
                CHECK(node->getRotation() * Z_AXIS == near(Z_AXIS));
            }
        }

        CHECK(node->getPosition() == glm::vec3(0.5f, 0.3f, 0.7f));
        CHECK(node->getScale() == glm::vec3(-1.0f, 2.0f, 1.0f));
    }

    // the x axis by default
    Node2d node({ .position = glm::vec2(1.0f, 1.0f) });
    node.lookat2d(glm::vec2(1.0f, 5.0f));
    CHECK(node.getRadians() == near(glm::radians(90.0f)));
    node.lookat2d(glm::vec2(1.0f, 5.0f), glm::radians(90.0f));
    CHECK(node.getRadians() == near(0.0f));
}

TEST_CASE("looking without a direction leaves the rotation alone")
{
    Node2d parent;
    Node2d* node = new Node2d({ .position = glm::vec2(1.0f, 2.0f), .radians = 0.5f });
    parent.addChild(node);
    const glm::quat rotation = node->getRotation();
    const float infinity = std::numeric_limits<float>::infinity();

    // on the node, infinite like the mouse of a camera that sees no layer 0, and a zero axis
    node->lookat2d(glm::vec2(1.0f, 2.0f));
    node->lookat2d(glm::vec2(infinity));
    node->lookat3d(glm::vec3(1.0f, 2.0f, 0.0f));
    node->lookat3d(glm::vec3(infinity));
    node->lookat3d(glm::vec3(5.0f), glm::vec3(0.0f));
    CHECK(node->getRotation() == rotation);

    for (const glm::vec2& scale : { glm::vec2(0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(0.0f, 1.0f) })
    {
        parent.setScale(scale);
        node->lookat2d(glm::vec2(5.0f));
        node->lookat3d(glm::vec3(5.0f));
        CHECK(node->getRotation() == rotation);
    }
}

TEST_CASE("a camera sees the target in the center of the image")
{
    const Viewport viewport(glm::ivec2(800, 400), Viewport::KeepDim::Width);
    const glm::vec2 center(400.0f, 200.0f);
    const glm::vec3 target(2.0f, -1.0f, 0.5f);

    for (std::size_t i = 0; i < PARENTS.size(); ++i)
    {
        CAPTURE(i);
        Node3d parent(PARENTS[i]);
        Camera3d* camera = new Camera3d(PerspectiveProjection(glm::radians(60.0f)));
        parent.addChild(camera);

        // through the abstract camera, like a scene would
        AbstractCamera& abstract = *camera;
        abstract.getNode().lookat3d(target);
        CHECK(abstract.worldToScreen(viewport, target) == near(center, 0.1f));
        CHECK(abstract.screenToRay(viewport, center).direction == near(directionTo(*camera, target), 1e-3f));

        // upright, so higher points are straight above
        const glm::vec2 above = abstract.worldToScreen(viewport, target + 0.2f * Y_AXIS);
        CHECK(above.x == near(center.x, 0.1f));
        CHECK(above.y < center.y);
    }

    // a 2d camera rolls until the target is on the right, also under a mirrored parent
    for (const glm::vec2& scale : { glm::vec2(1.0f), glm::vec2(-0.5f, 0.5f), glm::vec2(2.0f, -1.0f) })
    {
        CAPTURE(scale);
        Node2d parent({ .radians = 0.4f, .scale = scale });
        Camera2d* camera = new Camera2d(OrthographicProjection(1.0f));
        parent.addChild(camera);
        camera->lookat2d(glm::vec2(0.3f, -0.4f));
        CHECK(camera->worldToScreen(viewport, glm::vec2(0.3f, -0.4f)) == near(center + glm::vec2(200.0f, 0.0f), 0.1f));
    }
}
