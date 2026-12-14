#pragma once

#include <glm/glm.hpp>


struct TargetSize {
    enum class Mode {
        Scale,
        Pixels,
        FitWidth, // fixed pixel width, the height follows the window's aspect
        FitHeight // fixed pixel height, the width follows the window's aspect
    };

    Mode mode = Mode::Scale;
    float scale = 1.0f;
    int width = 0;
    int height = 0;

    TargetSize() = default;
    explicit TargetSize(float scaleIn);
    TargetSize(glm::ivec2 pixels);

    // factories
    static TargetSize fromScale(float scale);
    static TargetSize fromPixels(int width, int height);

    // present these with PresentFit::Stretch, they already match the window's aspect
    // an orthographic camera then shows 2 / zoom of the world along the fixed side and more or less along the other
    static TargetSize fitWidth(int width);
    static TargetSize fitHeight(int height);
};