#include "Harness.h"

#include <cstddef>
#include <stdexcept>
#include <type_traits>

using namespace kerf;
using namespace kerf::test;

namespace {

constexpr float DT = 0.016f;

// exposes the matrix the background is drawn with
class TestTextbox : public Textbox {
public:
    using Textbox::Textbox;
    using Textbox::getTextboxModelMatrix;
};

// default and params constructors, params never convert to a node silently
template <typename T>
constexpr bool hasNodeConstructors =
    std::is_default_constructible_v<T> &&
    std::is_constructible_v<T, const typename T::Params&> &&
    !std::is_convertible_v<const typename T::Params&, T>;

static_assert(hasNodeConstructors<Node2d> && hasNodeConstructors<Node3d>);
static_assert(hasNodeConstructors<Model2d> && hasNodeConstructors<Model3d>);
static_assert(hasNodeConstructors<Button> && hasNodeConstructors<Drag>);
static_assert(hasNodeConstructors<Textbox>);
static_assert(hasNodeConstructors<Drop> && hasNodeConstructors<DropAccordion>);
static_assert(hasNodeConstructors<StickyDrop> && hasNodeConstructors<StickyDropAccordion>);

// a lone position or (x, y, angle) pose has to go through params
static_assert(!std::is_constructible_v<Node2d, glm::vec2> && !std::is_constructible_v<Node2d, glm::vec3>);
static_assert(!std::is_constructible_v<Node3d, glm::vec3>);

// models take their color before the mesh, leaving it out does not compile
static_assert(std::is_constructible_v<Model2d, glm::vec2, float, glm::vec2, glm::vec4, Mesh*, Material*, Shader*>);
static_assert(!std::is_constructible_v<Model2d, glm::vec2, float, glm::vec2, Mesh*, Material*, Shader*>);
static_assert(std::is_constructible_v<Model3d, glm::vec3, glm::quat, glm::vec3, glm::vec4, Mesh*, Material*, Shader*>);
static_assert(!std::is_constructible_v<Model3d, glm::vec3, glm::quat, glm::vec3, Mesh*, Material*, Shader*>);

// the params of every model list color before mesh, or before material when the mesh is fixed
template <typename P>
constexpr bool listsColorFirst()
{
    if constexpr (requires(P params) { params.mesh; })
    {
        return offsetof(P, color) < offsetof(P, mesh);
    }
    else
    {
        return offsetof(P, color) < offsetof(P, material);
    }
}

static_assert(listsColorFirst<Model2d::Params>() && listsColorFirst<Model3d::Params>());
static_assert(listsColorFirst<Button::Params>() && listsColorFirst<Drag::Params>());
static_assert(listsColorFirst<Textbox::Params>());
static_assert(listsColorFirst<Drop::Params>() && listsColorFirst<DropAccordion::Params>());
static_assert(listsColorFirst<StickyDrop::Params>() && listsColorFirst<StickyDropAccordion::Params>());

Shader* defaultShader()
{
    return ShaderServer::getShader("default");
}

// presses the mouse on a node at the origin
void press(Button* button)
{
    button->updateButton(DT, { glm::vec3(0.0f, 0.0f, 10.0f), glm::vec3(0.0f, 0.0f, -1.0f) }, true, true, false);
}

} // namespace

TEST_CASE("base node params")
{
    sharedEngine();
    const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));

    CHECK(Node2d().getModelMatrix() == glm::mat4(1.0f));
    CHECK(Node3d().getModelMatrix() == glm::mat4(1.0f));
    CHECK(Model3d().getModelMatrix() == glm::mat4(1.0f));
    CHECK(Model3d().getColor() == glm::vec4(1.0f));

    // unnamed fields keep their defaults
    const Node2d layered({ .layer = 2.0f });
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
        .color = glm::vec4(0.5f),
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .shader = defaultShader(),
    });
    CHECK(model.getModelMatrix() == named3.getModelMatrix());
    CHECK(model.getMesh() == TestApp::quad());
    CHECK(model.getMaterial() == TestApp::white());
    CHECK(model.getShader() == defaultShader());
    CHECK(model.getColor() == glm::vec4(0.5f));
}

TEST_CASE("positional constructors set every field")
{
    sharedEngine();
    const glm::vec4 color(0.1f, 0.2f, 0.3f, 0.4f);
    const glm::vec2 position(1.0f, 2.0f);
    const glm::vec2 scale(3.0f, 4.0f);
    const glm::quat tilt = glm::angleAxis(0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::mat4 matrix = Node2d(position, 0.5f, scale).getModelMatrix();
    Mesh* mesh = TestApp::quad();
    Material* material = TestApp::white();
    Shader* shader = defaultShader();

    const Model2d flat(position, 0.5f, scale, color, mesh, material, shader);
    CHECK(flat.getModelMatrix() == matrix);
    CHECK(flat.getColor() == color);
    CHECK(flat.getMesh() == mesh);
    CHECK(flat.getMaterial() == material);
    CHECK(flat.getShader() == shader);

    const Model3d solid(glm::vec3(1.0f), tilt, glm::vec3(2.0f), color, mesh, material, shader);
    CHECK(solid.getModelMatrix() == Node3d(glm::vec3(1.0f), tilt, glm::vec3(2.0f)).getModelMatrix());
    CHECK(solid.getColor() == color);
    CHECK(solid.getMesh() == mesh);
    CHECK(solid.getMaterial() == material);
    CHECK(solid.getShader() == shader);

    // buttons have no color argument and start out white
    const auto surface = std::make_shared<BoxSurface>(glm::vec3(6.0f, 7.0f, 0.0f));
    const Button button(position, 0.5f, scale, mesh, material, shader, surface);
    CHECK(button.getModelMatrix() == matrix);
    CHECK(button.getColor() == glm::vec4(1.0f));
    CHECK(button.getMesh() == mesh);
    CHECK(button.getMaterial() == material);
    CHECK(button.getShader() == shader);
    CHECK(button.getSurface() == surface);
    const DropAccordion row(position, 0.5f, scale, mesh, material, shader, surface, 2.0f, 6.0f);
    CHECK(row.getSurface() == surface);
    CHECK(row.getFollowSpeed() == 2.0f);
    CHECK(row.getLength() == near(18.0f));
    const StickyDropAccordion sticky(position, 0.5f, scale, mesh, material, shader, surface, 0.25f, 2.0f, 6.0f);
    CHECK(sticky.getSurface() == surface);
    CHECK(sticky.getPullTime() == 0.25f);
    CHECK(sticky.getFollowSpeed() == 2.0f);
    CHECK(sticky.getLength() == near(18.0f));

    const Textbox textbox(
        TextContent{}, position, 0.5f, glm::vec2(1.0f, 2.0f), glm::vec2(3.0f, 4.0f), glm::vec2(0.1f, 0.2f),
        TextLayout::Wrap::EVEN, TextLayout::Alignment::BOTTOM_LEFT, glm::bvec2(false, true),
        TextLayout::Alignment::TOP_RIGHT, material, shader, 0.5f);
    CHECK(textbox.getColor() == glm::vec4(1.0f));
    CHECK(textbox.getWrap() == TextLayout::Wrap::EVEN);
    CHECK(textbox.getAlignment() == TextLayout::Alignment::BOTTOM_LEFT);
    CHECK(textbox.getPoseAlignment() == TextLayout::Alignment::TOP_RIGHT);
    CHECK(textbox.getMinSize() == glm::vec2(1.0f, 2.0f));
    CHECK(textbox.getMaxSize() == glm::vec2(3.0f, 4.0f));
    CHECK(textbox.getPadding() == glm::vec2(0.1f, 0.2f));
    CHECK(textbox.getOverflow() == glm::bvec2(false, true));
    CHECK(textbox.getLineGapScale() == 0.5f);
}

// every field a 2d model shares reaches the node, whatever its type
TEST_CASE_TEMPLATE("shared params", T, Model2d, Button, Drag, Textbox, Drop, DropAccordion, StickyDrop, StickyDropAccordion)
{
    sharedEngine();

    const T plain;
    CHECK(plain.getModelMatrix() == glm::mat4(1.0f));
    CHECK(plain.getMaterial() == nullptr);
    CHECK(plain.getShader() == nullptr);
    CHECK(plain.getColor() == glm::vec4(1.0f));

    typename T::Params params;
    params.position = glm::vec2(1.0f, 2.0f);
    params.radians = 0.5f;
    params.scale = glm::vec2(3.0f, 4.0f);
    params.layer = 5.0f;
    params.color = glm::vec4(0.1f, 0.2f, 0.3f, 0.4f);
    params.material = TestApp::white();
    params.shader = defaultShader();
    if constexpr (requires { params.mesh; })
    {
        params.mesh = TestApp::quad();
    }
    if constexpr (requires { params.surface; })
    {
        params.surface = std::make_shared<BoxSurface>(glm::vec3(6.0f, 7.0f, 0.0f));
    }
    if constexpr (requires { params.locked; })
    {
        params.locked = true;
    }

    const T node(params);
    CHECK(node.getPosition() == glm::vec3(1.0f, 2.0f, 5.0f));
    CHECK(node.getRadians() == near(0.5f));
    CHECK(node.getScale() == glm::vec3(3.0f, 4.0f, 1.0f));
    CHECK(node.getLayer() == 5.0f);
    CHECK(node.getMaterial() == params.material);
    CHECK(node.getShader() == params.shader);
    CHECK(node.getColor() == params.color);
    if constexpr (requires { params.mesh; })
    {
        CHECK(node.getMesh() == params.mesh);
    }
    if constexpr (requires { params.surface; })
    {
        CHECK(node.getSurface() == params.surface);
        CHECK(plain.getSurface() == nullptr);
    }
    if constexpr (requires { params.locked; })
    {
        CHECK(node.isLocked());
        CHECK(!plain.isLocked());
    }
}

TEST_CASE("drop params")
{
    sharedEngine();
    CHECK(DropAccordion().getFollowSpeed() == 14.0f);
    CHECK(DropAccordion().getCapacity() == -1);
    CHECK(DropAccordion({ .capacity = -5 }).getCapacity() == -1);
    CHECK(DropAccordion().getItemLayer() == 1.0f);
    CHECK(DropAccordion().getLength() == 2.0f);
    CHECK(DropAccordion({ .scale = glm::vec2(-0.5f, 1.0f), .length = 3.0f }).getLength() == 1.5f);
    CHECK(StickyDrop().getPullTime() == 1.0f);
    CHECK(StickyDrop({ .pullTime = 0.25f }).getPullTime() == 0.25f);
    CHECK(StickyDrop({ .pullTime = 0.0f }).getPullTime() > 0.0f);
    CHECK(StickyDropAccordion().getPullTime() == 1.0f);

    const DropAccordion row({ .length = 5.0f, .followSpeed = 2.0f, .capacity = 3, .itemLayer = 4.0f });
    CHECK(row.getLength() == 5.0f);
    CHECK(row.getFollowSpeed() == 2.0f);
    CHECK(row.getCapacity() == 3);
    CHECK(row.getItemLayer() == 4.0f);

    const StickyDropAccordion sticky({ .length = 5.0f, .followSpeed = 2.0f, .capacity = 3, .itemLayer = 4.0f, .pullTime = 0.5f });
    CHECK(sticky.getLength() == 5.0f);
    CHECK(sticky.getFollowSpeed() == 2.0f);
    CHECK(sticky.getCapacity() == 3);
    CHECK(sticky.getItemLayer() == 4.0f);
    CHECK(sticky.getPullTime() == 0.5f);

    // a full row refuses another card
    Scene scene;
    DropAccordion* single = new DropAccordion({ .capacity = 1 });
    Drag* first = new Drag();
    Drag* second = new Drag();
    scene.addNode(single);
    scene.addNode(first);
    scene.addNode(second);
    CHECK(single->insertDrag(first));
    CHECK(!single->insertDrag(second));
}

TEST_CASE("nodes without a surface are never hit")
{
    TestApp app;
    int presses = 0;
    for (Button* button : { new Button(), static_cast<Button*>(new Drag()), static_cast<Button*>(new Drop()),
                            static_cast<Button*>(new DropAccordion()), static_cast<Button*>(new StickyDrop()),
                            static_cast<Button*>(new StickyDropAccordion()) })
    {
        app.scene.addNode(button);
        button->setOnPressedCallback([&](float) { ++presses; });
        press(button);
        CHECK(!button->getIsHovered());
        CHECK(!button->getIsDown());
    }
    CHECK(presses == 0);
    CHECK(app.scene.getSelectedDrag() == nullptr);
    app.step();
}

TEST_CASE("a locked drag is hovered but not picked up")
{
    TestApp app;
    Drag* locked = new Drag({ .surface = std::make_shared<BoxSurface>(glm::vec3(1.0f, 1.0f, 0.0f)), .locked = true });
    Drag* loose = new Drag({ .surface = std::make_shared<BoxSurface>(glm::vec3(1.0f, 1.0f, 0.0f)) });
    app.scene.addNode(locked);
    app.scene.addNode(loose);

    press(locked);
    CHECK(locked->getIsHovered());
    CHECK(app.scene.getSelectedDrag() == nullptr);
    press(loose);
    CHECK(loose->getIsHovered());
    CHECK(app.scene.getSelectedDrag() == loose);
}

TEST_CASE("textbox params")
{
    TestApp app;
    FontServer::loadFont("arial", "resources/font/Arial.ttf", 32.0f);
    const TextContent content{ FontServer::getFont("arial"), { { "hi", TextStyle{ 0.1f } } } };

    const Textbox plain;
    CHECK(plain.getMesh() == MeshServer::getMesh("unit"));
    CHECK(plain.getWrap() == TextLayout::Wrap::NONE);
    CHECK(plain.getAlignment() == TextLayout::Alignment::TOP_LEFT);
    CHECK(plain.getPoseAlignment() == TextLayout::Alignment::CENTER);
    CHECK(plain.getOverflow() == glm::bvec2(true));
    CHECK(plain.getLineGapScale() == 1.0f);

    const Textbox full({
        .content = content,
        .wrap = TextLayout::Wrap::EVEN,
        .alignment = TextLayout::Alignment::BOTTOM_LEFT,
        .poseAlignment = TextLayout::Alignment::TOP_RIGHT,
        .minSize = glm::vec2(1.0f, 2.0f),
        .maxSize = glm::vec2(3.0f, 4.0f),
        .padding = glm::vec2(0.1f, 0.2f),
        .overflow = glm::bvec2(false, true),
        .lineGapScale = 0.5f,
        .textShader = defaultShader(),
    });
    std::string text;
    full.getString(text);
    CHECK(text == "hi");
    CHECK(full.getContent().font == content.font);
    CHECK(full.getWrap() == TextLayout::Wrap::EVEN);
    CHECK(full.getAlignment() == TextLayout::Alignment::BOTTOM_LEFT);
    CHECK(full.getPoseAlignment() == TextLayout::Alignment::TOP_RIGHT);
    CHECK(full.getMinSize() == glm::vec2(1.0f, 2.0f));
    CHECK(full.getMaxSize() == glm::vec2(3.0f, 4.0f));
    CHECK(full.getPadding() == glm::vec2(0.1f, 0.2f));
    CHECK(full.getOverflow() == glm::bvec2(false, true));
    CHECK(full.getLineGapScale() == 0.5f);
    CHECK(full.getTextShader() == defaultShader());

    // the box is centered on its position and follows its own scale
    const TestTextbox centered(Textbox::Params{
        .position = glm::vec2(1.0f, 2.0f),
        .scale = glm::vec2(2.0f),
        .layer = 3.0f,
        .minSize = glm::vec2(0.5f, 0.25f),
    });
    const glm::mat4 matrix = centered.getTextboxModelMatrix();
    CHECK(glm::vec3(matrix[3]) == near(glm::vec3(1.0f, 2.0f, 3.0f)));
    CHECK(glm::vec3(matrix * glm::vec4(0.5f, 0.5f, 0.0f, 1.0f)) == near(glm::vec3(1.5f, 2.25f, 3.0f)));

    // default and params textboxes draw, the corner is clear of the text
    const glm::vec4 red(1.0f, 0.0f, 0.0f, 1.0f);
    app.scene.addNode(new Textbox());
    app.scene.addNode(new Textbox({ .color = red, .material = TestApp::white(), .content = content, .minSize = glm::vec2(1.0f) }));
    CHECK(app.pixel(glm::vec2(0.4f, -0.4f)) == near(red, 0.01f));
}
