#include <kerf/render/shader/ShaderServer.h>
#include <stdexcept>
#include <utility>

#include <kerf/shared/Const.h>


namespace kerf {

std::unordered_map<std::string, std::unique_ptr<Shader>> ShaderServer::shaderMap;

void ShaderServer::loadShader(const std::string& shaderName, const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
{
    store(shaderName, std::make_unique<Shader>(shaderName, vertexShaderPath, fragmentShaderPath));
}

void ShaderServer::loadShaderFromSource(
    const std::string& shaderName,
    const char* vertexSrc,
    const char* fragmentSrc
)
{
    const std::string vertexLabel = shaderName + ".vert";
    const std::string fragmentLabel = shaderName + ".frag";
    store(shaderName, std::make_unique<Shader>(shaderName, vertexSrc, fragmentSrc, vertexLabel.c_str(), fragmentLabel.c_str()));
}

void ShaderServer::store(const std::string& shaderName, std::unique_ptr<Shader> shader)
{
    std::unique_ptr<Shader>& stored = shaderMap[shaderName];
    if (stored)
    {
        // the old program leaves with shader
        stored->swap(*shader);
        return;
    }
    stored = std::move(shader);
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