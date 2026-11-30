#include <kerf/engine/resource/ShaderServer.h>
#include <stdexcept>
#include <iostream>
#include <type_traits>

#include <glm/gtc/type_ptr.hpp>

#include <kerf/shared/Const.h>
#include <kerf/shared/Files.h>


namespace kerf {

// ------------------------------------------------------------
// Initialize static variables
// ------------------------------------------------------------

ShaderServer::DuplicatePolicy ShaderServer::duplicatePolicy = ShaderServer::DuplicatePolicy::Print;
std::unordered_map<std::string, std::unique_ptr<Shader>> ShaderServer::shaderMap;
GLuint Shader::boundProgram = 0;

// ------------------------------------------------------------
// Shader class
// ------------------------------------------------------------

Shader::Shader(const std::string& name, const std::string& vertexShaderPath, const std::string& fragmentShaderPath) : name(name)
{
    init(vertexShaderPath, fragmentShaderPath);
}

Shader::Shader(
    const std::string& name,
    const char* vertexSrc,
    const char* fragmentSrc,
    const char* vertexLabel,
    const char* fragmentLabel
) : name(name)
{
    compile(vertexSrc, fragmentSrc, vertexLabel, fragmentLabel);
}

Shader::~Shader()
{
    destroy();
}

void Shader::compile(
    const char* vertexSrc,
    const char* fragmentSrc,
    const char* vertexLabel,
    const char* fragmentLabel
)
{
    this->vShaderID = glCreateShader(GL_VERTEX_SHADER);
    this->fShaderID = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vShaderID, 1, &vertexSrc, nullptr);
    glShaderSource(fShaderID, 1, &fragmentSrc, nullptr);

    int rc = 0;
    glCompileShader(vShaderID);
    glGetShaderiv(vShaderID, GL_COMPILE_STATUS, &rc);
    if (rc == GL_FALSE)
    {
        char log[512];
        glGetShaderInfoLog(vShaderID, sizeof(log), nullptr, log);
        throw std::runtime_error(ANSI_RED + "[Shader] vertex shader compilation failed (" + vertexLabel + "):\n" + ANSI_RESET + log);
    }

    glCompileShader(fShaderID);
    glGetShaderiv(fShaderID, GL_COMPILE_STATUS, &rc);
    if (rc == GL_FALSE)
    {
        char log[512];
        glGetShaderInfoLog(fShaderID, sizeof(log), nullptr, log);
        throw std::runtime_error(ANSI_RED + "[Shader] fragment shader compilation failed (" + fragmentLabel + "):\n" + ANSI_RESET + log);
    }

    this->programID = glCreateProgram();
    glAttachShader(programID, vShaderID);
    glAttachShader(programID, fShaderID);
    glBindFragDataLocation(programID, 0, "oColor");
    glBindFragDataLocation(programID, 1, "oNormal");
    glLinkProgram(programID);
    glGetProgramiv(programID, GL_LINK_STATUS, &rc);
    if (rc == GL_FALSE)
    {
        char log[512];
        glGetProgramInfoLog(programID, sizeof(log), nullptr, log);
        throw std::runtime_error(ANSI_RED + "[Shader] linking failed (" + vertexLabel + " + " + fragmentLabel + "):\n" + ANSI_RESET + log);
    }
}

void Shader::init(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
{
    const std::string vShaderSrc = Files::readTextFile(Files::resolvePath(vertexShaderPath));
    const std::string fShaderSrc = Files::readTextFile(Files::resolvePath(fragmentShaderPath));
    compile(vShaderSrc.c_str(), fShaderSrc.c_str(), vertexShaderPath.c_str(), fragmentShaderPath.c_str());
}

void Shader::destroy()
{
    if (vShaderID)
    {
        glDeleteShader(vShaderID);
        vShaderID = 0;
    }
    if (fShaderID)
    {
        glDeleteShader(fShaderID);
        fShaderID = 0;
    }
    if (programID)
    {
        // deleted ids can be reused so forget this one if it was bound
        if (boundProgram == programID)
        {
            boundProgram = 0;
        }
        glDeleteProgram(programID);
        programID = 0;
    }
}

GLuint Shader::getProgramID()
{
    return programID;
}

GLint Shader::getUniformLocation(const std::string& name)
{
    return glGetUniformLocation(programID, name.c_str());
}

void Shader::setUniform(const std::string& name, const UniformType& value)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0)
    {
        return;
    }
    bind();

    std::visit([&](const auto& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            glUniform1i(loc, arg ? 1 : 0);
        } else if constexpr (std::is_same_v<T, uint8_t> || std::is_same_v<T, uint16_t>) {
            glUniform1ui(loc, static_cast<GLuint>(arg));
        } else if constexpr (std::is_same_v<T, uint32_t>) {
            glUniform1ui(loc, arg);
        } else if constexpr (std::is_same_v<T, int8_t> || std::is_same_v<T, int16_t>) {
            glUniform1i(loc, static_cast<GLint>(arg));
        } else if constexpr (std::is_same_v<T, int32_t>) {
            glUniform1i(loc, arg);
        } else if constexpr (std::is_same_v<T, float>) {
            glUniform1f(loc, arg);
        } else if constexpr (std::is_same_v<T, glm::vec2>) {
            glUniform2fv(loc, 1, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::vec3>) {
            glUniform3fv(loc, 1, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::vec4>) {
            glUniform4fv(loc, 1, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::mat4>) {
            glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::mat3>) {
            glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::mat2>) {
            glUniformMatrix2fv(loc, 1, GL_FALSE, glm::value_ptr(arg));
        } else if constexpr (std::is_same_v<T, glm::quat>) {
            glUniform4fv(loc, 1, glm::value_ptr(arg));
        }
    }, value);
}

void Shader::setUniform(const std::string& name, std::span<const float> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniform1fv(loc, static_cast<GLsizei>(values.size()), values.data());
}

void Shader::setUniform(const std::string& name, std::span<const int32_t> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniform1iv(loc, static_cast<GLsizei>(values.size()), values.data());
}

void Shader::setUniform(const std::string& name, std::span<const glm::vec2> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniform2fv(loc, static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
}

void Shader::setUniform(const std::string& name, std::span<const glm::vec3> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniform3fv(loc, static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
}

void Shader::setUniform(const std::string& name, std::span<const glm::vec4> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniform4fv(loc, static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
}

void Shader::setUniform(const std::string& name, std::span<const glm::mat4> values)
{
    const GLint loc = getUniformLocation(name);
    if (loc < 0 || values.empty())
    {
        return;
    }
    bind();
    glUniformMatrix4fv(loc, static_cast<GLsizei>(values.size()), GL_FALSE, glm::value_ptr(values[0]));
}

GLuint Shader::getAttributeLocation(const std::string& name)
{
    return glGetAttribLocation(programID, name.c_str());
}

const std::string& Shader::getName() const
{
    return name;
}

void Shader::bind()
{
    // check if already bound
    if (boundProgram == programID)
    {
        return;
    }
    
    glUseProgram(programID);
    boundProgram = programID;
}

void Shader::unbind()
{
    glUseProgram(0);
    boundProgram = 0;
}

// ------------------------------------------------------------
// ShaderServer class
// ------------------------------------------------------------

void ShaderServer::loadShader(const std::string& shaderName, const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
{
    // if shader doesn't exist, simply build it
    if (shaderMap.find(shaderName) == shaderMap.end()) 
    {
        shaderMap[shaderName] = std::make_unique<Shader>(shaderName, vertexShaderPath, fragmentShaderPath);
        return;
    }

    // handle the case when the shader does exist
    switch (duplicatePolicy)
    {
        case ShaderServer::DuplicatePolicy::Error:
            throw std::runtime_error(ANSI_RED + "[ShaderServer] " + shaderName + " shader already exists!" + ANSI_RESET);

        case ShaderServer::DuplicatePolicy::Print:
            std::cerr << ANSI_YELLOW << "[ShaderServer] " + shaderName + " shader already exists!" << ANSI_RESET << std::endl;
            return;

        case ShaderServer::DuplicatePolicy::Ignore:
            return;

        // rebuild the shader with the new vertex and fragment
        case ShaderServer::DuplicatePolicy::Replace:
        {
            auto replacement = std::make_unique<Shader>(shaderName, vertexShaderPath, fragmentShaderPath);
            shaderMap[shaderName] = std::move(replacement);
            return;
        }

        // should never reach
        default: 
            throw std::runtime_error(ANSI_RED + "[ShaderServer] invalid duplicate policy!" + ANSI_RESET);
    }
}

void ShaderServer::loadShaderFromSource(
    const std::string& shaderName,
    const char* vertexSrc,
    const char* fragmentSrc
)
{
    const std::string vertexLabel = shaderName + ".vert";
    const std::string fragmentLabel = shaderName + ".frag";

    if (shaderMap.find(shaderName) == shaderMap.end())
    {
        shaderMap[shaderName] = std::make_unique<Shader>(
            shaderName, vertexSrc, fragmentSrc, vertexLabel.c_str(), fragmentLabel.c_str()
        );
        return;
    }

    switch (duplicatePolicy)
    {
        case ShaderServer::DuplicatePolicy::Error:
            throw std::runtime_error(ANSI_RED + "[ShaderServer] " + shaderName + " shader already exists!" + ANSI_RESET);

        case ShaderServer::DuplicatePolicy::Print:
            std::cerr << ANSI_YELLOW << "[ShaderServer] " + shaderName + " shader already exists!" << ANSI_RESET << std::endl;
            return;

        case ShaderServer::DuplicatePolicy::Ignore:
            return;

        case ShaderServer::DuplicatePolicy::Replace:
            shaderMap[shaderName] = std::make_unique<Shader>(
                shaderName, vertexSrc, fragmentSrc, vertexLabel.c_str(), fragmentLabel.c_str()
            );
            return;

        default:
            throw std::runtime_error(ANSI_RED + "[ShaderServer] invalid duplicate policy!" + ANSI_RESET);
    }
}

Shader* ShaderServer::getShader(const std::string& shaderName) 
{
    auto itr = shaderMap.find(shaderName);
    if (itr == shaderMap.end()) 
    {
        throw std::runtime_error(ANSI_RED + "[ShaderServer] " + shaderName + " shader not found!" + ANSI_RESET);
    }
    return itr->second.get();
}

void ShaderServer::removeShader(const std::string& shaderName)
{
    auto itr = shaderMap.find(shaderName);
    if (itr == shaderMap.end()) 
    {
        throw std::runtime_error(ANSI_RED + "[ShaderServer] " + shaderName + " shader not found!" + ANSI_RESET);
    }
    shaderMap.erase(itr);
}

} // namespace kerf