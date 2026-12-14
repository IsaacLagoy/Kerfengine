#include <kerf/render/shared/Viewport.h>


namespace kerf {

Viewport::Viewport(const glm::ivec2& size, KeepDim keepDim)
{
    setSize(size, keepDim);
    setScreenRect(glm::vec4(0.0f, 0.0f, glm::vec2(size)));
}

// ------------------------------------------------
// Functions
// ------------------------------------------------

glm::vec2 Viewport::screenToNdc(const glm::vec2& screen) const
{
    return glm::vec2(
        ((screen.x - screenRect.x) / screenRect.z) * 2.0f - 1.0f,
        1.0f - ((screen.y - screenRect.y) / screenRect.w) * 2.0f
    );
}

glm::vec2 Viewport::ndcToScreen(const glm::vec2& ndc) const
{
    return glm::vec2(
        screenRect.x + (ndc.x + 1.0f) * 0.5f * screenRect.z,
        screenRect.y + (1.0f - ndc.y) * 0.5f * screenRect.w
    );
}

// ------------------------------------------------
// Getters
// ------------------------------------------------

const glm::ivec2& Viewport::getSize() const
{
    return size;
}

float Viewport::getAspect() const
{
    return static_cast<float>(size.x) / static_cast<float>(size.y);
}

Viewport::KeepDim Viewport::getKeepDim() const
{
    return keepDim;
}

const glm::vec4& Viewport::getScreenRect() const
{
    return screenRect;
}

// ------------------------------------------------
// Setters
// ------------------------------------------------

void Viewport::setSize(const glm::ivec2& size, KeepDim keepDim)
{
    this->size = glm::max(size, glm::ivec2(1));
    this->keepDim = keepDim;
}

void Viewport::setScreenRect(const glm::vec4& screenRect)
{
    // conversions divide by the width and height
    this->screenRect = glm::max(screenRect, glm::vec4(screenRect.x, screenRect.y, 1.0f, 1.0f));
}

} // namespace kerf
