#pragma once

#include <kerf/node/Model2d.h>
#include <kerf/text/TextLayout.h>

#include <glad/glad.h>


namespace kerf {
    

class Textbox : public Model2d {
public:
    struct Params {
        glm::vec2 position = glm::vec2(0.0f);
        float radians = 0.0f;
        glm::vec2 scale = glm::vec2(1.0f);
        float layer = 0.0f;

        // of the background, the mesh is always the unit square
        Material* material = nullptr;
        Shader* shader = nullptr;
        glm::vec4 color = glm::vec4(1.0f);

        TextContent content = {};
        TextLayout::Wrap wrap = TextLayout::Wrap::NONE;
        TextLayout::Alignment alignment = TextLayout::Alignment::TOP_LEFT;
        glm::bvec2 overflow = glm::bvec2(true);
        glm::vec2 minSize = glm::vec2(0.0f);
        glm::vec2 maxSize = glm::vec2(-1.0f);
        glm::vec2 padding = glm::vec2(0.0f);
        float lineGapScale = 1.0f;
        TextLayout::Alignment poseAlignment = TextLayout::Alignment::CENTER;
        Shader* textShader = nullptr;
    };

private:
    TextContent content;

    // formatting variables
    TextLayout::Wrap wrap = TextLayout::Wrap::INVALID;

    // the alignment of the text within the textbox
    TextLayout::Alignment alignment = TextLayout::Alignment::INVALID;

    // whether to overflow the textbox if the text is too long
    // does nothing if there is no max size
    glm::bvec2 overflow = glm::bvec2(true);

    glm::vec2 minSize = glm::vec2(0.0f);
    glm::vec2 maxSize = glm::vec2(-1.0f);
    glm::vec2 padding = glm::vec2(0.0f);
    float lineGapScale = 1.0f;

    // the alignment of the textbox itself relative to its position
    TextLayout::Alignment poseAlignment = TextLayout::Alignment::INVALID;

    // layout variables
    TextLayout layout;
    bool layoutDirty = true;

    // shader for the glyphs
    // must accept text.vert's vertex layout (pos.xy, uv, color)
    Shader* textShader = nullptr;

    // dynamic glyph mesh: pos.xy, uv, color. Not a Mesh (wrong vertex layout).
    GLuint vao = 0;
    GLuint vbo = 0;
    int vertCount = 0;

public:
    explicit Textbox();
    explicit Textbox(const Params& params);
    Textbox(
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
        float lineGapScale = 1.0f
    );
    ~Textbox() override;

    // disable copying and moving
    Textbox(const Textbox&) = delete;
    Textbox& operator=(const Textbox&) = delete;
    Textbox(Textbox&&) = delete;
    Textbox& operator=(Textbox&&) = delete;

    // setters
    void setContent(const TextContent& content);
    void setWrap(TextLayout::Wrap wrap);
    void setAlignment(TextLayout::Alignment alignment);
    void setOverflow(const glm::bvec2& overflow);
    void setMinSize(const glm::vec2& minSize);
    void setMaxSize(const glm::vec2& maxSize);
    void setPadding(const glm::vec2& padding);
    void setLineGapScale(float lineGapScale);
    void setPoseAlignment(TextLayout::Alignment poseAlignment);
    void setTextShader(Shader* textShader);

    // getters
    const TextContent& getContent() const;
    void getString(std::string& string) const;
    TextLayout::Wrap getWrap() const;
    TextLayout::Alignment getAlignment() const;
    const glm::bvec2& getOverflow() const;
    const glm::vec2& getMinSize() const;
    const glm::vec2& getMaxSize() const;
    const glm::vec2& getPadding() const;
    float getLineGapScale() const;
    TextLayout::Alignment getPoseAlignment() const;
    Shader* getTextShader() const;

    // Local size of the background mesh at scale (1, 1).
    // Rebuilds layout when content or constraints have changed.
    glm::vec2 getSize();

protected:
    virtual void draw(const glm::mat4& viewProjection) override;

    // sizes
    glm::mat4 getBaseModelMatrix() const;
    glm::mat4 getTextModelMatrix() const;
    glm::mat4 getTextboxModelMatrix() const;
    glm::vec2 getEffectiveSize() const;
    glm::vec2 getEffectiveMaxSize() const;

private:
    void initBuffers();
    void destroyBuffers();
    void rebuildIfDirty();
};

} // namespace kerf