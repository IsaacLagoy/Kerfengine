#include <kerf/kerf.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <type_traits>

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

constexpr int SIZE = 64;
constexpr float DT = 0.016f;

struct Assets {
    Mesh* mesh;
    Material* material;
    Shader* shader;
    Font* font;
};

// exposes the matrix the background is drawn with
class TestTextbox : public Textbox {
public:
    using Textbox::Textbox;
    using Textbox::getTextboxModelMatrix;
};

bool isNear(float a, float b)
{
    return glm::abs(a - b) < 1e-4f;
}

bool isNear(const glm::vec3& a, const glm::vec3& b)
{
    return glm::distance(a, b) < 1e-4f;
}

// default and params constructors, params never convert to a node silently
template <typename T>
constexpr bool hasNodeConstructors =
    std::is_default_constructible_v<T> &&
    std::is_constructible_v<T, const typename T::Params&> &&
    !std::is_convertible_v<const typename T::Params&, T>;

static_assert(hasNodeConstructors<Node2d> && hasNodeConstructors<Node3d>);
static_assert(hasNodeConstructors<Model2d> && hasNodeConstructors<Model3d>);
static_assert(hasNodeConstructors<Button> && hasNodeConstructors<Drag> && hasNodeConstructors<RigidBody>);
static_assert(hasNodeConstructors<Textbox>);
static_assert(hasNodeConstructors<Drop> && hasNodeConstructors<DropAccordion>);
static_assert(hasNodeConstructors<StickyDrop> && hasNodeConstructors<StickyDropAccordion>);

// a lone position or (x, y, angle) pose has to go through params
static_assert(!std::is_constructible_v<Node2d, glm::vec2> && !std::is_constructible_v<Node2d, glm::vec3>);
static_assert(!std::is_constructible_v<Node3d, glm::vec3>);

// every field a 2d model shares reaches the node, whatever its type
template <typename T>
void checkSharedFields(const Assets& assets)
{
    {
        T node;
        CHECK(node.getModelMatrix() == glm::mat4(1.0f));
        CHECK(node.getMaterial() == nullptr && node.getShader() == nullptr);
        CHECK(node.getColor() == glm::vec4(1.0f));
    }

    typename T::Params params;
    params.position = glm::vec2(1.0f, 2.0f);
    params.radians = 0.5f;
    params.scale = glm::vec2(3.0f, 4.0f);
    params.layer = 5.0f;
    params.material = assets.material;
    params.shader = assets.shader;
    params.color = glm::vec4(0.1f, 0.2f, 0.3f, 0.4f);
    if constexpr (requires { params.mesh; })
    {
        params.mesh = assets.mesh;
    }
    if constexpr (requires { params.collider; })
    {
        params.collider = Collider2D::box(6.0f, 7.0f);
    }
    if constexpr (requires { params.locked; })
    {
        params.locked = true;
    }

    T node(params);
    CHECK(node.getPosition() == glm::vec3(1.0f, 2.0f, 5.0f));
    CHECK(isNear(node.getRadians(), 0.5f));
    CHECK(node.getScale() == glm::vec3(3.0f, 4.0f, 1.0f));
    CHECK(node.getLayer() == 5.0f);
    CHECK(node.getMaterial() == assets.material && node.getShader() == assets.shader);
    CHECK(node.getColor() == params.color);
    if constexpr (requires { params.mesh; })
    {
        CHECK(node.getMesh() == assets.mesh);
    }
    if constexpr (requires { params.collider; })
    {
        CHECK(node.getCollider().type == ColliderType::BOX);
        CHECK(node.getCollider().boxShape.width == 6.0f && node.getCollider().boxShape.height == 7.0f);
    }
    if constexpr (requires { params.locked; })
    {
        CHECK(node.isLocked());
        CHECK(!T().isLocked());
    }
}

void runBaseChecks(const Assets& assets)
{
    const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));

    CHECK(Node2d().getModelMatrix() == glm::mat4(1.0f));
    CHECK(Node3d().getModelMatrix() == glm::mat4(1.0f));
    CHECK(Model3d().getModelMatrix() == glm::mat4(1.0f));

    // unnamed fields keep their defaults
    Node2d layered({ .layer = 2.0f });
    CHECK(layered.getPosition() == glm::vec3(0.0f, 0.0f, 2.0f));
    CHECK(layered.getScale() == glm::vec3(1.0f));

    // params and positional constructors agree
    const Node2d named({ .position = glm::vec2(1.0f, 2.0f), .radians = 0.5f, .scale = glm::vec2(3.0f, 4.0f) });
    CHECK(named.getModelMatrix() == Node2d(glm::vec2(1.0f, 2.0f), 0.5f, glm::vec2(3.0f, 4.0f)).getModelMatrix());
    const Node3d named3({ .position = glm::vec3(1.0f, 2.0f, 3.0f), .rotation = tilt, .scale = glm::vec3(4.0f, 5.0f, 6.0f) });
    CHECK(named3.getModelMatrix() == Node3d(glm::vec3(1.0f, 2.0f, 3.0f), tilt, glm::vec3(4.0f, 5.0f, 6.0f)).getModelMatrix());

    const Model3d model({
        .position = glm::vec3(1.0f, 2.0f, 3.0f),
        .rotation = tilt,
        .scale = glm::vec3(4.0f, 5.0f, 6.0f),
        .mesh = assets.mesh,
        .material = assets.material,
        .shader = assets.shader,
        .color = glm::vec4(0.5f)
    });
    CHECK(model.getModelMatrix() == named3.getModelMatrix());
    CHECK(model.getMesh() == assets.mesh && model.getMaterial() == assets.material && model.getShader() == assets.shader);
    CHECK(model.getColor() == glm::vec4(0.5f));

    std::cout << "base node checks passed" << std::endl;
}

void runSharedFieldChecks(const Assets& assets)
{
    checkSharedFields<Model2d>(assets);
    checkSharedFields<Button>(assets);
    checkSharedFields<Drag>(assets);
    checkSharedFields<RigidBody>(assets);
    checkSharedFields<Textbox>(assets);
    checkSharedFields<Drop>(assets);
    checkSharedFields<DropAccordion>(assets);
    checkSharedFields<StickyDrop>(assets);
    checkSharedFields<StickyDropAccordion>(assets);

    std::cout << "shared field checks passed" << std::endl;
}

void runOwnFieldChecks()
{
    // velocities have no getters, so step the body
    RigidBody body({ .layer = 5.0f, .velocity = glm::vec2(1.0f, 2.0f), .angularVelocity = 3.0f });
    body.update(0.1f);
    CHECK(isNear(body.getPosition(), glm::vec3(0.1f, 0.2f, 5.0f)));
    CHECK(isNear(body.getRadians(), 0.3f));

    RigidBody still;
    still.update(0.1f);
    CHECK(still.getModelMatrix() == glm::mat4(1.0f));

    CHECK(DropAccordion().getFollowSpeed() == 14.0f);
    CHECK(DropAccordion().getCapacity() == -1 && DropAccordion({ .capacity = -5 }).getCapacity() == -1);
    CHECK(DropAccordion().getItemLayer() == 1.0f);
    CHECK(StickyDrop().getPullTime() == 1.0f && StickyDrop({ .pullTime = 0.25f }).getPullTime() == 0.25f);
    CHECK(StickyDrop({ .pullTime = 0.0f }).getPullTime() > 0.0f);

    const DropAccordion row({ .followSpeed = 2.0f, .capacity = 3, .itemLayer = 4.0f });
    CHECK(row.getFollowSpeed() == 2.0f && row.getCapacity() == 3 && row.getItemLayer() == 4.0f);

    const StickyDropAccordion sticky({ .followSpeed = 2.0f, .capacity = 3, .itemLayer = 4.0f, .pullTime = 0.5f });
    CHECK(sticky.getFollowSpeed() == 2.0f && sticky.getCapacity() == 3 && sticky.getItemLayer() == 4.0f);
    CHECK(sticky.getPullTime() == 0.5f);
    CHECK(StickyDropAccordion().getPullTime() == 1.0f);

    // a full row refuses another card
    Scene scene;
    DropAccordion* single = new DropAccordion({ .capacity = 1 });
    Drag* first = new Drag();
    Drag* second = new Drag();
    scene.addNode(single);
    scene.addNode(first);
    scene.addNode(second);
    CHECK(single->insertDrag(first) && !single->insertDrag(second));

    std::cout << "own field checks passed" << std::endl;
}

// presses the mouse on a node at the origin
void press(Button* button)
{
    button->updateButton(DT, glm::vec2(0.0f), true, true, false);
}

void runInputChecks(Engine& engine)
{
    Camera camera(SIZE, SIZE, 1.0f);
    Scene scene;
    scene.setCamera(&camera);

    // without a collider a button is never hit, and a scene can still update it
    Drag* bareDrag = new Drag();
    for (Button* button : { new Button(), static_cast<Button*>(bareDrag), static_cast<Button*>(new Drop()),
                            static_cast<Button*>(new DropAccordion()), static_cast<Button*>(new StickyDrop()),
                            static_cast<Button*>(new StickyDropAccordion()) })
    {
        scene.addNode(button);
        button->setOnPressedCallback([](float) { CHECK(false); });
        press(button);
        CHECK(!button->getIsHovered() && !button->getIsDown());
    }
    CHECK(scene.getSelectedDrag() == nullptr);
    scene.update(DT, engine.getMouse());

    // asking the collider itself is still an error
    bool threw = false;
    try
    {
        Collider2D().isPointInside(glm::vec2(0.0f));
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }
    CHECK(threw);

    // a collider from params is hit, a locked drag can't be picked up
    Drag* locked = new Drag({ .collider = Collider2D::box(1.0f, 1.0f), .locked = true });
    Drag* loose = new Drag({ .collider = Collider2D::box(1.0f, 1.0f) });
    scene.addNode(locked);
    scene.addNode(loose);
    press(locked);
    CHECK(locked->getIsHovered() && scene.getSelectedDrag() == nullptr);
    press(loose);
    CHECK(loose->getIsHovered() && scene.getSelectedDrag() == loose);

    std::cout << "input checks passed" << std::endl;
}

void runTextboxChecks(Engine& engine, const Assets& assets)
{
    const TextContent content{ assets.font, { { "hi", TextStyle{ 0.1f } } } };

    const Textbox plain;
    CHECK(plain.getMesh() == ObjServer::getMesh("unit"));
    CHECK(plain.getWrap() == TextLayout::Wrap::NONE);
    CHECK(plain.getAlignment() == TextLayout::Alignment::TOP_LEFT);
    CHECK(plain.getPoseAlignment() == TextLayout::Alignment::CENTER);
    CHECK(plain.getOverflow() == glm::bvec2(true) && plain.getLineGapScale() == 1.0f);

    const Textbox full({
        .content = content,
        .wrap = TextLayout::Wrap::EVEN,
        .alignment = TextLayout::Alignment::BOTTOM_LEFT,
        .overflow = glm::bvec2(false, true),
        .minSize = glm::vec2(1.0f, 2.0f),
        .maxSize = glm::vec2(3.0f, 4.0f),
        .padding = glm::vec2(0.1f, 0.2f),
        .lineGapScale = 0.5f,
        .poseAlignment = TextLayout::Alignment::TOP_RIGHT,
        .textShader = assets.shader
    });
    std::string text;
    full.getString(text);
    CHECK(text == "hi" && full.getContent().font == assets.font);
    CHECK(full.getWrap() == TextLayout::Wrap::EVEN);
    CHECK(full.getAlignment() == TextLayout::Alignment::BOTTOM_LEFT);
    CHECK(full.getOverflow() == glm::bvec2(false, true));
    CHECK(full.getMinSize() == glm::vec2(1.0f, 2.0f) && full.getMaxSize() == glm::vec2(3.0f, 4.0f));
    CHECK(full.getPadding() == glm::vec2(0.1f, 0.2f) && full.getLineGapScale() == 0.5f);
    CHECK(full.getPoseAlignment() == TextLayout::Alignment::TOP_RIGHT);
    CHECK(full.getTextShader() == assets.shader);

    // the box is centered on its position and follows its own scale
    const TestTextbox centered(Textbox::Params{
        .position = glm::vec2(1.0f, 2.0f),
        .scale = glm::vec2(2.0f),
        .layer = 3.0f,
        .minSize = glm::vec2(0.5f, 0.25f)
    });
    const glm::mat4 matrix = centered.getTextboxModelMatrix();
    CHECK(isNear(glm::vec3(matrix[3]), glm::vec3(1.0f, 2.0f, 3.0f)));
    CHECK(isNear(glm::vec3(matrix * glm::vec4(0.5f, 0.5f, 0.0f, 1.0f)), glm::vec3(1.5f, 2.25f, 3.0f)));

    // default and params textboxes draw, read back the background
    const Target target(TargetSize::fromPixels(SIZE, SIZE), Filter::Nearest, {
        TargetPlane("uColor", Format::RGBA8, glm::vec4(0.0f), false),
        TargetPlane("uNormal", Format::RGB16F, glm::vec4(0.0f), false),
        TargetPlane("uDepth", Format::Depth24, glm::vec4(1.0f), false)
    });
    target.ensureSize(SIZE, SIZE);
    target.clearPlane("uColor");
    target.clearPlane("uNormal");
    target.clearPlane("uDepth");

    const glm::vec4 red(1.0f, 0.0f, 0.0f, 1.0f);
    Camera camera(SIZE, SIZE, 1.0f);
    Scene scene;
    scene.setCamera(&camera);
    scene.addNode(new Textbox());
    scene.addNode(new Textbox({ .material = assets.material, .color = red, .content = content, .minSize = glm::vec2(1.0f) }));
    engine.setScene(&scene);
    engine.scenePass(target);
    engine.setScene(nullptr);

    glm::vec4 color(0.0f);
    target.beginOutput();
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(SIZE / 2, SIZE / 2, 1, 1, GL_RGBA, GL_FLOAT, &color[0]);
    target.endOutput();
    CHECK(glm::distance(color, red) < 0.01f);

    std::cout << "textbox params checks passed" << std::endl;
}

} // namespace

int main()
{
    Engine engine(SIZE, SIZE);
    ObjServer::loadMesh("quad", "resources/mesh/quad.obj");
    FontServer::loadFont("arial", "resources/font/Arial.ttf", 32.0f);
    Material material(TextureServer::getTexture("white"));
    const Assets assets{
        ObjServer::getMesh("quad"), &material, ShaderServer::getShader("default"), FontServer::getFont("arial")
    };

    runBaseChecks(assets);
    runSharedFieldChecks(assets);
    runOwnFieldChecks();
    runInputChecks(engine);
    runTextboxChecks(engine, assets);
    return 0;
}
