#include "Harness.h"

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a texture name that is taken is replaced in place")
{
    sharedEngine();
    TextureServer::loadTexture("replaced", "resources/image/white.png");
    Texture* texture = TextureServer::getTexture("replaced");
    const GLuint first = texture->getLoc();

    TextureServer::loadTexture("replaced", "resources/image/fan.png");
    CHECK(TextureServer::getTexture("replaced") == texture);
    CHECK(texture->getWidth() == 502);
    CHECK(texture->getHeight() == 474);
    CHECK(glIsTexture(first) == GL_FALSE);
    CHECK(glIsTexture(texture->getLoc()) == GL_TRUE);

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(TextureServer::loadTexture("replaced", "resources/image/missing.png"), std::runtime_error);
    CHECK(texture->getWidth() == 502);

    TextureServer::removeTexture("replaced");
}
