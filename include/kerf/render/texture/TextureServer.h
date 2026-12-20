#pragma once

#include <kerf/render/texture/Texture.h>
#include <unordered_map>
#include <memory>
#include <string>


namespace kerf {

/**
 * @brief Global class used to load and service file-backed textures.
 *
 * Stores textures as unique_ptrs and cleans them up at program end.
 * Empty render-target textures should be constructed directly, not through this server.
 */
class TextureServer {
private:
    static std::unordered_map<std::string, std::unique_ptr<Texture>> textureMap;

    // a taken name is replaced in place, so pointers to the old texture stay valid
    static void store(const std::string& textureName, std::unique_ptr<Texture> texture);

public:
    TextureServer() = delete;
    ~TextureServer() = delete;

    /**
     * @brief Load an image into the server.
     *
     * @param textureName key for accessing the texture
     * @param imagePath path relative to the executable, or absolute
     */
    static void loadTexture(const std::string& textureName, const std::string& imagePath);
    static void loadTextureFromMemory(const std::string& textureName, const unsigned char* data, int size);

    static Texture* getTexture(const std::string& textureName);

    static void removeTexture(const std::string& textureName);
    static void clear() { textureMap.clear(); }
};

} // namespace kerf