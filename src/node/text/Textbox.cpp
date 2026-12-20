#include <kerf/node/text/Textbox.h>
#include <kerf/render/material/Material.h>
#include <kerf/render/shader/ShaderServer.h>
#include <kerf/render/texture/TextureServer.h>
#include <kerf/render/mesh/MeshServer.h>
#include <kerf/shared/Math.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>


namespace kerf {

// Matches shaders/text.vert locations 0, 1, 2.
struct TextVertex {
    float x, y, u, v, r, g, b, a;
};

Textbox::Textbox() : Textbox(Params{}) {}

Textbox::Textbox(const Params& params) :
    Model2d({
        .position = params.position,
        .radians = params.radians,
        .scale = params.scale,
        .layer = params.layer,
        .color = params.color,
        .mesh = MeshServer::getMesh("unit"),
        .material = params.material,
        .shader = params.shader,
    }),
    content(params.content),
    wrap(params.wrap),
    alignment(params.alignment),
    poseAlignment(params.poseAlignment),
    minSize(params.minSize),
    maxSize(params.maxSize),
    padding(params.padding),
    overflow(params.overflow),
    lineGapScale(params.lineGapScale),
    textShader(params.textShader)
{
    initBuffers();
}

Textbox::Textbox(
    const TextContent& content,
    const glm::vec2& position,
    float angle,
    const glm::vec2& minSize,
    const glm::vec2& maxSize,
    const glm::vec2& padding,
    TextLayout::Wrap wrap,
    TextLayout::Alignment alignment,
    const glm::bvec2& overflow,
    TextLayout::Alignment poseAlignment,
    Material* material,
    Shader* shader,
    float lineGapScale
) :
    Model2d(position, angle, glm::vec2(1.0f), glm::vec4(1.0f), MeshServer::getMesh("unit"), material, shader),
    content(content),
    wrap(wrap),
    alignment(alignment),
    poseAlignment(poseAlignment),
    minSize(minSize),
    maxSize(maxSize),
    padding(padding),
    overflow(overflow),
    lineGapScale(lineGapScale)
{
    initBuffers();
}

Textbox::~Textbox()
{
    destroyBuffers();
}

void Textbox::setContent(const TextContent& content)
{
    this->content = content;
    layoutDirty = true;
}

void Textbox::setWrap(TextLayout::Wrap wrap)
{
    this->wrap = wrap;
    layoutDirty = true;
}

void Textbox::setAlignment(TextLayout::Alignment alignment)
{
    this->alignment = alignment;
    layoutDirty = true;
}

void Textbox::setOverflow(const glm::bvec2& overflow)
{
    this->overflow = overflow;
    layoutDirty = true;
}

void Textbox::setMinSize(const glm::vec2& minSize)
{
    this->minSize = minSize;
    layoutDirty = true;
}

void Textbox::setMaxSize(const glm::vec2& maxSize)
{
    this->maxSize = maxSize;
    layoutDirty = true;
}

void Textbox::setPadding(const glm::vec2& padding)
{
    this->padding = padding;
    layoutDirty = true;
}

void Textbox::setLineGapScale(float lineGapScale)
{
    this->lineGapScale = lineGapScale;
    layoutDirty = true;
}

void Textbox::setPoseAlignment(TextLayout::Alignment poseAlignment)
{
    this->poseAlignment = poseAlignment;
    // should only shift the mesh, not change the layout: no need to be dirty
}

void Textbox::setTextShader(Shader* textShader)
{
    this->textShader = textShader;
}

const TextContent& Textbox::getContent() const
{
    return content;
}

void Textbox::getString(std::string& string) const
{
    std::string text = "";
    for (const TextSpan& span : content.spans) {
        text += span.text;
    }
    string = text;
}

TextLayout::Wrap Textbox::getWrap() const
{
    return wrap;
}

TextLayout::Alignment Textbox::getAlignment() const
{
    return alignment;
}

const glm::bvec2& Textbox::getOverflow() const
{
    return overflow;
}

const glm::vec2& Textbox::getMinSize() const
{
    return minSize;
}

const glm::vec2& Textbox::getMaxSize() const
{
    return maxSize;
}

const glm::vec2& Textbox::getPadding() const
{
    return padding;
}

float Textbox::getLineGapScale() const
{
    return lineGapScale;
}

TextLayout::Alignment Textbox::getPoseAlignment() const
{
    return poseAlignment;
}

Shader* Textbox::getTextShader() const
{
    return textShader;
}

glm::vec2 Textbox::getLocalSize()
{
    rebuildIfDirty();
    return getEffectiveSize();
}

void Textbox::draw(const glm::mat4& viewProjection)
{
    rebuildIfDirty();

    if (getColor().a > 0.0f)
    {
        AbstractModel::draw(viewProjection, getTextboxModelMatrix());
    }

    // draw text TODO comment
    if (vertCount > 0)
    {
        // bind shader, falling back to the engine's text shader
        Shader* textShader = this->textShader ? this->textShader : ShaderServer::getShader("text");
        textShader->bind();

        // same uniforms as the background; shaders skip ones they don't declare
        for (const auto& [name, value] : getUniforms())
        {
            textShader->setUniform(name, value);
        }

        GLint loc = textShader->getUniformLocation("uViewProjection");
        if (loc >= 0)
        {
            glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(viewProjection));
        }

        loc = textShader->getUniformLocation("uModel");
        if (loc >= 0)
        {
            glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(getTextModelMatrix()));
        }

        // Atlas coverage is in .r; blend with scene sprites then restore GL state.
        // only draw buffer 0 blends since some drivers corrupt integer planes when blending is on
        const GLboolean blendWasEnabled = glIsEnabledi(GL_BLEND, 0);
        GLint srcRGB = 0, dstRGB = 0, srcAlpha = 0, dstAlpha = 0;
        glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
        glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);

        glEnablei(GL_BLEND, 0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        loc = textShader->getUniformLocation("uAtlas");
        if (loc >= 0)
        {
            glActiveTexture(GL_TEXTURE0);
            content.font->getAtlas()->bind();
            glUniform1i(loc, 0);
        }

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, vertCount);
        glBindVertexArray(0);

        if (!blendWasEnabled) {
            glDisablei(GL_BLEND, 0);
        }
        glBlendFuncSeparate(srcRGB, dstRGB, srcAlpha, dstAlpha);
    }

    // draw children
    Node3d::draw(viewProjection);
}

// TODO comment
void Textbox::initBuffers()
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), reinterpret_cast<void*>(0));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), reinterpret_cast<void*>(offsetof(TextVertex, u)));
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(TextVertex), reinterpret_cast<void*>(offsetof(TextVertex, r)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Textbox::destroyBuffers()
{
    if (vbo) 
    {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }

    if (vao) 
    {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
}

void Textbox::rebuildIfDirty()
{
    if (!layoutDirty) {
        return;
    }
    layoutDirty = false;

    // CPU positions, per-glyph color.
    glm::vec2 effMaxSize = getEffectiveMaxSize();
    layout = TextLayout(content, effMaxSize.x, effMaxSize.y, wrap, alignment, overflow, lineGapScale);

    // GPU: two triangles per glyph. Color is per-vertex for mixed runs.
    std::vector<TextVertex> verts;
    verts.reserve(layout.chars.size() * 6);

    for (const LaidOutChar& lc : layout.chars) {
        if (!lc.font) {
            continue;
        }

        // get glyph and scale
        const Glyph& g = lc.font->getGlyph(static_cast<unsigned char>(lc.c));
        const float s  = lc.displayScale;
        // Layout space: (0,0) is top-left of the padded content area.
        // Origin → box mapping lives on getTextModelMatrix(), not here.
        const float x0 = lc.xStart + g.x0 * s;
        const float x1 = lc.xStart + g.x1 * s;
        const float y0 = lc.baselineY + g.y0 * s;
        const float y1 = lc.baselineY + g.y1 * s;
        const float r  = lc.color.r;
        const float gv = lc.color.g;
        const float b  = lc.color.b;
        const float a  = lc.color.a;

        // add vertices (the two triangles)
        verts.push_back({ x0, y0, g.u0, g.v0, r, gv, b, a });
        verts.push_back({ x1, y0, g.u1, g.v0, r, gv, b, a });
        verts.push_back({ x1, y1, g.u1, g.v1, r, gv, b, a });

        verts.push_back({ x0, y0, g.u0, g.v0, r, gv, b, a });
        verts.push_back({ x1, y1, g.u1, g.v1, r, gv, b, a });
        verts.push_back({ x0, y1, g.u0, g.v1, r, gv, b, a });
    }

    // upload to GPU
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(TextVertex)), verts.data(), GL_DYNAMIC_DRAW);
    glBindVertexArray(0);

    // update vertex count
    vertCount = static_cast<int>(verts.size());
}

// TODO cache this computation or smth
glm::mat4 Textbox::getBaseModelMatrix() const
{
    // compute effective box scale
    glm::vec2 size = getEffectiveSize();
    glm::vec2 half = 0.5f * size;

    // offset from the pivot based on alignment
    glm::vec2 boxPos(0.0f);
    switch (poseAlignment) 
    {
        case TextLayout::Alignment::TOP_LEFT: boxPos = glm::vec2(half.x, -half.y); break;
        case TextLayout::Alignment::TOP_RIGHT: boxPos = glm::vec2(-half.x, -half.y); break;
        case TextLayout::Alignment::BOTTOM_LEFT: boxPos = glm::vec2(half.x, half.y); break;
        case TextLayout::Alignment::BOTTOM_RIGHT: boxPos = glm::vec2(-half.x, half.y); break;
        case TextLayout::Alignment::CENTER: break;
        default: throw std::invalid_argument("Invalid pose alignment");
    }

    // Pivot is the world position, so a parent transform moves and scales the text.
    // Rebuilt from world parts rather than the model matrix, so a parent never shears it.
    const glm::mat4 world = computeModelMatrix(getWorldPosition(), getWorldRotation(), getWorldScale());
    return glm::translate(world, glm::vec3(boxPos, 0.0f));
}

glm::mat4 Textbox::getTextModelMatrix() const
{
    const glm::vec2 size = getEffectiveSize();
    const glm::vec2 half = 0.5f * size;
    const glm::vec2 inner = size - 2.0f * padding;

    // Layout is packed tight at the padded top-left. Shift the block inside
    // the inner rect (the sized box, not maxSize).
    glm::vec2 extra(0.0f);
    const bool wrapOwnsX =
        (wrap == TextLayout::Wrap::EVEN || wrap == TextLayout::Wrap::CENTER) &&
        inner.x > 0.0f;
    switch (alignment) {
        case TextLayout::Alignment::TOP_LEFT:
            break;
        case TextLayout::Alignment::TOP_RIGHT:
            if (!wrapOwnsX) {
                extra.x = inner.x - layout.totalWidth;
            }
            break;
        case TextLayout::Alignment::BOTTOM_LEFT:
            extra.y = -(inner.y - layout.totalHeight);
            break;
        case TextLayout::Alignment::BOTTOM_RIGHT:
            if (!wrapOwnsX) {
                extra.x = inner.x - layout.totalWidth;
            }
            extra.y = -(inner.y - layout.totalHeight);
            break;
        case TextLayout::Alignment::CENTER:
            if (!wrapOwnsX) {
                extra.x = 0.5f * (inner.x - layout.totalWidth);
            }
            extra.y = -0.5f * (inner.y - layout.totalHeight);
            break;
        default:
            break;
    }

    const glm::vec3 origin(
        -half.x + padding.x + extra.x,
        half.y - padding.y + extra.y,
        0.0f);
    return glm::translate(getBaseModelMatrix(), origin);
}

glm::mat4 Textbox::getTextboxModelMatrix() const
{
    return glm::scale(getBaseModelMatrix(), glm::vec3(getEffectiveSize(), 1.0f));
}

glm::vec2 Textbox::getEffectiveSize() const
{
    glm::vec2 size = glm::max(minSize, glm::vec2(layout.totalWidth + 2.0f * padding.x, layout.totalHeight + 2.0f * padding.y));
    // A non-positive max on an axis means that axis is unbounded.
    if (maxSize.x > 0.0f) {
        size.x = glm::min(size.x, maxSize.x);
    }
    if (maxSize.y > 0.0f) {
        size.y = glm::min(size.y, maxSize.y);
    }
    return size;
}

glm::vec2 Textbox::getEffectiveMaxSize() const
{
    return maxSize - 2.0f * padding;
}

} // namespace kerf