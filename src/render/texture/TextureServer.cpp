#include <kerf/render/texture/TextureServer.h>
#include <stdexcept>

#include <kerf/shared/Const.h>


namespace kerf {

std::unordered_map<std::string, std::unique_ptr<Texture>> TextureServer::textureMap;

void TextureServer::loadTexture(const std::string& textureName, const std::string& imagePath)
{
    store(textureName, std::make_unique<Texture>(textureName, imagePath));
}

void TextureServer::loadTextureFromMemory(const std::string& textureName, const unsigned char* data, int size)
{
    store(textureName, std::make_unique<Texture>(textureName, data, size));
}

void TextureServer::store(const std::string& textureName, std::unique_ptr<Texture> texture)
{
    std::unique_ptr<Texture>& stored = textureMap[textureName];
    if (stored)
    {
        // the old image leaves with texture
        stored->swap(*texture);
        return;
    }
    stored = std::move(texture);
}

Texture* TextureServer::getTexture(const std::string& textureName)
{
    auto itr = textureMap.find(textureName);
    if (itr == textureMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[TextureServer] " + textureName + " texture not found!" + ANSI_RESET);
    }
    return itr->second.get();
}

void TextureServer::removeTexture(const std::string& textureName)
{
    auto itr = textureMap.find(textureName);
    if (itr == textureMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[TextureServer] " + textureName + " texture not found!" + ANSI_RESET);
    }
    textureMap.erase(itr);
}

} // namespace kerf