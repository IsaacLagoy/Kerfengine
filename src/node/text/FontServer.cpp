#include <kerf/node/text/FontServer.h>
#include <stdexcept>

#include <kerf/shared/Const.h>


namespace kerf {
    
std::unordered_map<std::string, std::unique_ptr<Font>> FontServer::fontMap;

void FontServer::loadFont(const std::string& fontName, const std::string& fontPath, float pixelHeight)
{
    store(fontName, std::make_unique<Font>(fontName, fontPath, pixelHeight));
}

void FontServer::store(const std::string& fontName, std::unique_ptr<Font> font)
{
    std::unique_ptr<Font>& stored = fontMap[fontName];
    if (stored)
    {
        // the old atlas leaves with font
        stored->swap(*font);
        return;
    }
    stored = std::move(font);
}

Font* FontServer::getFont(const std::string& fontName)
{
    auto itr = fontMap.find(fontName);
    if (itr == fontMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[FontServer] " + fontName + " font not found!" + ANSI_RESET);
    }
    return itr->second.get();
}

void FontServer::removeFont(const std::string& fontName)
{
    auto itr = fontMap.find(fontName);
    if (itr == fontMap.end())
    {
        throw std::runtime_error(ANSI_RED + "[FontServer] " + fontName + " font not found!" + ANSI_RESET);
    }
    fontMap.erase(itr);
}

} // namespace kerf