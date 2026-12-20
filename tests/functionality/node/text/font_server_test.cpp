#include "Harness.h"

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a font name that is taken is replaced in place")
{
    sharedEngine();
    FontServer::loadFont("replaced", "resources/font/Arial.ttf", 32.0f);
    Font* font = FontServer::getFont("replaced");
    const GLuint firstAtlas = font->getAtlas()->getLoc();

    FontServer::loadFont("replaced", "resources/font/Medieval.ttf", 48.0f);
    CHECK(FontServer::getFont("replaced") == font);
    CHECK(font->getPixelHeight() == 48.0f);
    CHECK(glIsTexture(firstAtlas) == GL_FALSE);

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(FontServer::loadFont("replaced", "resources/font/missing.ttf", 64.0f), std::runtime_error);
    CHECK(font->getPixelHeight() == 48.0f);

    FontServer::removeFont("replaced");
}
