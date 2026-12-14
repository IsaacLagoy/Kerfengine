#pragma once

#include <kerf/render/pipeline/Target.h>
#include <span>


namespace kerf {

class Scene;
class Shader;
class AbstractContext;
class Viewport;

class RenderSystem {
public:
    // sets the viewport's size from the output
    void scenePass(
        Scene* scene,
        Viewport& viewport,
        int framebufferWidth,
        int framebufferHeight,
        Target output
    );

    void postPass(
        Scene* scene,
        const Viewport& viewport,
        int framebufferWidth,
        int framebufferHeight,
        Shader* shader,
        std::span<const Target> inputs,
        Target output
    );

    // sets where the viewport lands in the window
    void present(
        AbstractContext& context,
        Viewport& viewport,
        int windowWidth,
        int windowHeight,
        Target color,
        PresentFit fit,
        Filter filter,
        const Target& screen // drawn to instead of the window when set
    );
};

} // namespace kerf
