#include <kerf/render/pipeline/TargetSize.h>


TargetSize::TargetSize(float scaleIn)
    : mode(Mode::Scale)
    , scale(scaleIn)
{
}

TargetSize::TargetSize(glm::ivec2 pixels)
    : mode(Mode::Pixels)
    , width(pixels.x)
    , height(pixels.y)
{
}

TargetSize TargetSize::fromScale(float scale)
{
    return TargetSize(scale);
}

TargetSize TargetSize::fromPixels(int width, int height)
{
    TargetSize size;
    size.mode = Mode::Pixels;
    size.width = width;
    size.height = height;
    return size;
}

TargetSize TargetSize::fitWidth(int width)
{
    TargetSize size;
    size.mode = Mode::FitWidth;
    size.width = width;
    return size;
}

TargetSize TargetSize::fitHeight(int height)
{
    TargetSize size;
    size.mode = Mode::FitHeight;
    size.height = height;
    return size;
}
