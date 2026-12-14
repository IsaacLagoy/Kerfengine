#include "Harness.h"

using namespace kerf;
using namespace kerf::test;

TEST_CASE("text wraps, aligns and keeps its colors")
{
    TestApp app({ .size = glm::ivec2(400, 300) });
    FontServer::loadFont("arial", "resources/font/Arial.ttf", 48.0f);

    app.scene.addNode(new Textbox({
        .color = glm::vec4(0.2f, 0.25f, 0.35f, 1.0f),
        .material = TestApp::white(),
        .content = {
            FontServer::getFont("arial"),
            {
                { "The quick brown fox ", { 0.2f, glm::vec4(1.0f) } },
                { "jumps over", { 0.2f, glm::vec4(1.0f, 0.6f, 0.2f, 1.0f) } },
            }
        },
        .wrap = TextLayout::Wrap::CENTER,
        .alignment = TextLayout::Alignment::CENTER,
        .minSize = glm::vec2(1.4f, 1.0f),
        .maxSize = glm::vec2(1.4f, 1.0f),
        .padding = glm::vec2(0.1f),
    }));
    app.checkGolden("wrapped_text");
}
