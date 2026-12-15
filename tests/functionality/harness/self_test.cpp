#include "Harness.h"

using namespace kerf;
using namespace kerf::test;

TEST_CASE("image comparison")
{
    const Image gray(10, 10, { 100, 100, 100, 255 });
    Image other = gray;
    CHECK(gray.isFlat());
    CHECK(compareImages(gray, other).matches);

    // small differences everywhere are fine
    other = Image(10, 10, { 105, 100, 100, 255 });
    CHECK(compareImages(gray, other).matches);
    CHECK(compareImages(gray, other).largestDifference == 5);

    // a large one is not, unless enough pixels may differ
    other = gray;
    other.at(3, 2) = { 200, 100, 100, 255 };
    CHECK(!other.isFlat());
    const ImageComparison result = compareImages(gray, other);
    CHECK(!result.matches);
    CHECK(result.differentPixels == 1);
    CHECK(result.difference.at(3, 2) == Pixel{ 255, 0, 0, 255 });
    CHECK(result.difference.at(0, 0) == Pixel{ 25, 25, 25, 255 });
    CHECK(compareImages(gray, other, { .pixels = 0.01f }).matches);

    CHECK(!compareImages(gray, Image(10, 9, { 100, 100, 100, 255 })).matches);
}

TEST_CASE("images survive saving and tile in reading order")
{
    Image image(3, 2, { 0, 0, 0, 255 });
    image.at(2, 0) = { 10, 20, 30, 255 };
    const std::filesystem::path path = testRun().outputFolder / "saved.png";
    image.save(path);
    CHECK(Image::load(path).pixels == image.pixels);
    CHECK_THROWS(Image::load(path.parent_path() / "missing.png"));

    const Pixel red = { 255, 0, 0, 255 };
    const Pixel green = { 0, 255, 0, 255 };
    const Pixel blue = { 0, 0, 255, 255 };
    const Image sheet = tileImages({ Image(8, 6, red), Image(8, 6, green), Image(8, 6, blue) });
    CHECK(sheet.width == 20);
    CHECK(sheet.height == 16);
    CHECK(sheet.at(0, 0) == red);
    CHECK(sheet.at(19, 0) == green);
    CHECK(sheet.at(0, 15) == blue);
}

TEST_CASE("time only moves in steps")
{
    TestApp app({ .dt = 0.1f });
    int frames = 0;
    app.onFrame = [&](float dt) {
        CHECK(dt == 0.1f);
        ++frames;
    };

    app.stepTo(1.0f);
    CHECK(frames == 10);
    CHECK(app.getTime() == near(1.0f));
    app.stepTo(1.0f);
    CHECK(frames == 10);
    CHECK_THROWS(app.stepTo(0.5f));
}

TEST_CASE("two runs draw the same frames")
{
    const auto run = [] {
        TestApp app({ .size = glm::ivec2(200, 150) });
        Model2d* square = new Model2d({
            .position = glm::vec2(-0.5f, 0.0f),
            .scale = glm::vec2(0.2f),
            .mesh = TestApp::quad(),
            .material = TestApp::white(),
        });
        app.scene.addNode(square);
        app.onFrame = [&](float dt) {
            square->setPosition(glm::vec2(square->getPosition()) + glm::vec2(0.7f, 0.1f) * dt);
            square->setRadians(square->getRadians() + 1.3f * dt);
        };
        app.stepTo(0.8f);
        return app.grab();
    };
    const Image first = run();
    CHECK(!first.isFlat());
    CHECK(first.pixels == run().pixels);
}

TEST_CASE("scene dump")
{
    TestApp app;
    Node2d* hand = new Node2d({ .position = glm::vec2(0.5f, 0.0f), .layer = 1.0f });
    hand->setName("hand");
    CHECK(hand->getName() == "hand");

    Drag* card = new Drag({
        .radians = glm::half_pi<float>(),
        .scale = glm::vec2(0.1f, 0.2f),
        .layer = 0.5f,
        .color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
        .mesh = TestApp::quad(),
        .surface = std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)),
    });
    card->setName("card");
    hand->addChild(card);
    app.scene.addNode(hand);
    app.scene.addNode(new Button({ .position = glm::vec2(-1.0f, 0.75f) }));

    app.mouse.moveTo(glm::vec2(0.5f, 0.0f));
    app.mouse.press();
    CHECK(app.dump() ==
        "scene: 4 nodes, 2 buttons, dragging Drag \"card\"\n"
        "  Camera2d  pos (0.000, 0.000)  layer 0.000  [in use]\n"
        "  Node2d \"hand\"  pos (0.500, 0.000)  layer 1.000  px (600, 300)\n"
        "    Drag \"card\"  pos (0.500, 0.000)  layer 1.500  scale (0.100, 0.200, 1.000)  turn 90.000deg  px (600, 300)"
        "  color (1.000, 0.000, 0.000, 1.000)  [hovered]  [down]\n"
        "  Button  pos (-1.000, 0.750)  layer 0.000  px (0, 0)  color (1.000, 1.000, 1.000, 1.000)  [no mesh]  [no surface]\n");
}

TEST_CASE("scene dump marks what is behind a perspective camera")
{
    TestApp app;
    app.scene.addNode(new Node2d({ .layer = 5.0f }));
    app.step();
    CHECK(app.dump().find("[behind camera]") == std::string::npos);

    app.camera.setProjection(PerspectiveProjection(glm::radians(60.0f)));
    app.camera.setLayer(2.0f);
    app.step();
    CHECK(app.dump().find("[behind camera]") != std::string::npos);

    app.camera.setLayer(8.0f);
    app.step();
    CHECK(app.dump().find("[behind camera]") == std::string::npos);
}
