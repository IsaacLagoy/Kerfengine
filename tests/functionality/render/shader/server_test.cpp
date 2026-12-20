#include "Harness.h"

#include <stdexcept>

using namespace kerf;
using namespace kerf::test;

namespace {

const char* const VERTEX = "#version 330 core\nlayout(location = 0) in vec3 aPos;\nvoid main() { gl_Position = vec4(aPos, 1.0); }\n";

// each keeps a different uniform
const char* const FRAGMENT_FIRST = "#version 330 core\nuniform vec4 uFirst;\nout vec4 color;\nvoid main() { color = uFirst; }\n";
const char* const FRAGMENT_SECOND = "#version 330 core\nuniform vec4 uSecond;\nout vec4 color;\nvoid main() { color = uSecond; }\n";

} // namespace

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

    // a replacement that fails keeps the old one
    CHECK_THROWS_AS(ShaderServer::loadShaderFromSource("replaced", VERTEX, "not glsl"), std::runtime_error);
    CHECK(shader->getUniformLocation("uSecond") != -1);

    ShaderServer::removeShader("replaced");
}
