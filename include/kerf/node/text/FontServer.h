#pragma once

#include <kerf/node/text/Font.h>
#include <memory>
#include <string>
#include <unordered_map>


namespace kerf {

/**
 * @brief Global cache of Font objects, same pattern as TextureServer / ShaderServer.
 *
 * Call loadFont once after the GL context exists, then getFont from any Text node.
 * Owns the unique_ptrs so atlases are freed at program end (or clear()).
 *
 * Not instantiable: everything is static.
 */
class FontServer {
private:
    static std::unordered_map<std::string, std::unique_ptr<Font>> fontMap;

    // a taken name is replaced in place, so pointers to the old font stay valid
    static void store(const std::string& fontName, std::unique_ptr<Font> font);

public:
    FontServer() = delete;
    ~FontServer() = delete;

    /**
     * @brief Bake a .ttf into an atlas and store it under fontName.
     *
     * pixelHeight is raster resolution only. Display size is TextStyle.size
     * and Node3d::scale.
     */
    static void loadFont(const std::string& fontName, const std::string& fontPath, float pixelHeight);

    static Font* getFont(const std::string& fontName);

    static void removeFont(const std::string& fontName);
    static void clear() { fontMap.clear(); }
};

} // namespace kerf