#include <kerf/node/text/Font.h>
#include <kerf/render/texture/Texture.h>

#include <kerf/shared/Const.h>
#include <kerf/shared/Files.h>

// stb_truetype implementation lives in this translation unit only.
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>


namespace kerf {
    
Font::Font(const std::string& name, const std::string& fontPath, float pixelHeight) :
    pixelHeight(pixelHeight),
    name(name)
{
    // ------------------------------------------------
    // 1. Load the .ttf into memory (stb needs the whole file)
    // ------------------------------------------------
    const std::string resolved = Files::resolvePath(fontPath);

    std::ifstream file(resolved, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error(ANSI_RED + "[Font] could not open " + resolved + ANSI_RESET);
    }

    const size_t size = static_cast<size_t>(file.tellg());
    file.seekg(0);
    std::vector<unsigned char> ttfBuffer(size);
    file.read(reinterpret_cast<char*>(ttfBuffer.data()), static_cast<std::streamsize>(size));

    stbtt_fontinfo info;
    if (!stbtt_InitFont(&info, ttfBuffer.data(), 0)) {
        throw std::runtime_error(ANSI_RED + "[Font] stbtt_InitFont failed for " + resolved + ANSI_RESET);
    }

    // ------------------------------------------------
    // 2. Rasterize Unicode codepoints 0..255 into one atlas bitmap.
    //    That is Latin-1, so ¢ (U+00A2) is included. Text stores one byte
    //    per character, and that byte is the index into glyphs[].
    //    Oversampling = extra samples per pixel for sharper small text.
    // ------------------------------------------------
    stbtt_packedchar packedChars[256];
    std::vector<unsigned char> atlasBitmap;
    bool packed = false;
    for (int dim : {512, 1024, 2048}) {
        atlasW = dim; // TODO remove hardcoded value
        atlasH = dim;
        atlasBitmap.assign(static_cast<size_t>(atlasW) * static_cast<size_t>(atlasH), 0);

        stbtt_pack_context packCtx;
        if (!stbtt_PackBegin(&packCtx, atlasBitmap.data(), atlasW, atlasH, 0, 1, nullptr)) {
            continue;
        }
        stbtt_PackSetOversampling(&packCtx, 2, 2);

        const int packedOk = stbtt_PackFontRange(
            &packCtx, ttfBuffer.data(), 0, pixelHeight, 0, 256, packedChars);
        stbtt_PackEnd(&packCtx);

        if (packedOk) {
            packed = true;
            break;
        }
    }
    if (!packed) {
        throw std::runtime_error(
            ANSI_RED + "[Font] atlas pack failed for " + resolved + ANSI_RESET);
    }

    // ------------------------------------------------
    // 3. Font-wide vertical metrics, converted from font units to atlas pixels
    // ------------------------------------------------
    int rawAscent = 0, rawDescent = 0, rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);
    const float scale = stbtt_ScaleForPixelHeight(&info, pixelHeight);
    ascent = static_cast<float>(rawAscent) * scale;
    descent = static_cast<float>(rawDescent) * scale;
    lineGap = static_cast<float>(rawLineGap) * scale;

    // ------------------------------------------------
    // 4. Per-glyph quads + UVs. stb y grows down from the pen;
    //    negate Y so layout/draw match the engine's y-up pose.
    // ------------------------------------------------
    for (int c = 0; c < 256; ++c) {
        // Missing codepoints share the font's .notdef; leave them unpacked
        // so layout skips the byte instead of drawing a box.
        if (stbtt_FindGlyphIndex(&info, c) == 0) {
            continue;
        }

        stbtt_aligned_quad q;
        float dummyX = 0.0f, dummyY = 0.0f;
        stbtt_GetPackedQuad(packedChars, atlasW, atlasH, c, &dummyX, &dummyY, &q, 0);

        Glyph& g = glyphs[c];
        g.x0 = q.x0;
        g.x1 = q.x1;
        g.y0 = -q.y0;
        g.y1 = -q.y1;
        g.u0 = q.s0;
        g.v0 = q.t0;
        g.u1 = q.s1;
        g.v1 = q.t1;
        g.advance = packedChars[c].xadvance;
        glyphPacked[c] = true;
    }

    // Coverage only: fragment shader reads .r as alpha.
    atlas = new Texture(atlasW, atlasH, GL_R8, GL_RED, GL_UNSIGNED_BYTE);
    atlas->setPixels(atlasW, atlasH, atlasBitmap.data());
}

Font::~Font()
{
    delete atlas;
    atlas = nullptr;
}

void Font::swap(Font& other) noexcept
{
    std::swap(atlas, other.atlas);
    std::swap(atlasW, other.atlasW);
    std::swap(atlasH, other.atlasH);
    std::swap(pixelHeight, other.pixelHeight);
    std::swap(ascent, other.ascent);
    std::swap(descent, other.descent);
    std::swap(lineGap, other.lineGap);
    std::swap(glyphs, other.glyphs);
    std::swap(glyphPacked, other.glyphPacked);
    std::swap(name, other.name);
}

const Glyph& Font::getGlyph(unsigned char c) const
{
    return glyphs[c];
}

bool Font::hasGlyph(unsigned char c) const
{
    return glyphPacked[c];
}

} // namespace kerf