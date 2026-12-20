#include "Harness.h"
#include <kerf/shared/Files.h>

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace kerf;
using namespace kerf::test;

namespace {

const char* const VERTEX = "#version 330 core\nlayout(location = 0) in vec3 aPos;\nvoid main() { gl_Position = vec4(aPos, 1.0); }\n";

// each keeps a different uniform
const char* const FRAGMENT_FIRST = "#version 330 core\nuniform vec4 uFirst;\nout vec4 color;\nvoid main() { color = uFirst; }\n";
const char* const FRAGMENT_SECOND = "#version 330 core\nuniform vec4 uSecond;\nout vec4 color;\nvoid main() { color = uSecond; }\n";

// one second of silence, 8 bit mono
std::string writeSilence()
{
    constexpr std::uint32_t RATE = 8000;
    const std::string path = (Files::executableDirectory() / "replace.wav").string();
    std::ofstream file(path, std::ios::binary);
    const auto put = [&](std::uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i)
        {
            file.put(static_cast<char>(value >> (8 * i)));
        }
    };

    file << "RIFF";
    put(36 + RATE, 4);
    file << "WAVEfmt ";
    put(16, 4);
    put(1, 2);
    put(1, 2);
    put(RATE, 4);
    put(RATE, 4);
    put(1, 2);
    put(8, 2);
    file << "data";
    put(RATE, 4);
    file << std::string(RATE, static_cast<char>(128));
    return path;
}

} // namespace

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

TEST_CASE("a shader name that is taken is replaced in place")
{
    sharedEngine();
    ShaderServer::loadShaderFromSource("replaced", VERTEX, FRAGMENT_FIRST);
    Shader* shader = ShaderServer::getShader("replaced");
    const GLuint first = shader->getProgramID();
    CHECK(shader->getUniformLocation("uFirst") != -1);

    ShaderServer::loadShaderFromSource("replaced", VERTEX, FRAGMENT_SECOND);
    CHECK(ShaderServer::getShader("replaced") == shader);
    CHECK(shader->getUniformLocation("uFirst") == -1);
    CHECK(shader->getUniformLocation("uSecond") != -1);
    CHECK(glIsProgram(first) == GL_FALSE);

    CHECK_THROWS_AS(ShaderServer::loadShaderFromSource("replaced", VERTEX, "not glsl"), std::runtime_error);
    CHECK(shader->getUniformLocation("uSecond") != -1);

    ShaderServer::removeShader("replaced");
}

TEST_CASE("a mesh name that is taken is replaced in place")
{
    sharedEngine();
    ObjServer::loadMesh("replaced", "resources/mesh/quad.obj");
    Mesh* mesh = ObjServer::getMesh("replaced");
    CHECK(mesh->getVertices().size() == 4);

    ObjServer::loadMesh("replaced", "resources/mesh/cube.obj");
    CHECK(ObjServer::getMesh("replaced") == mesh);
    CHECK(mesh->getVertices().size() == 8);

    CHECK_THROWS_AS(ObjServer::loadMesh("replaced", "resources/mesh/missing.obj"), std::runtime_error);
    CHECK(mesh->getVertices().size() == 8);

    ObjServer::removeMesh("replaced");
}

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

    CHECK_THROWS_AS(FontServer::loadFont("replaced", "resources/font/missing.ttf", 64.0f), std::runtime_error);
    CHECK(font->getPixelHeight() == 48.0f);

    FontServer::removeFont("replaced");
}

TEST_CASE("a sound name that is taken is replaced and its sounds stop")
{
    TestApp app;
    const std::string path = writeSilence();
    SoundServer::loadSound("replaced", path);
    const Sound sound = SoundServer::play("replaced");
    CHECK(sound.isPlaying());

    SoundServer::loadSound("replaced", path);
    CHECK(!sound.isPlaying());
    CHECK(SoundServer::play("replaced").isPlaying());

    CHECK_THROWS_AS(SoundServer::loadSound("replaced", "missing.wav"), std::runtime_error);
    CHECK(SoundServer::play("replaced").isPlaying());

    SoundServer::removeSound("replaced");
}
