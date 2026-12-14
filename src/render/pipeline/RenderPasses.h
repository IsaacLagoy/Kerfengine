#pragma once

#include <kerf/render/pipeline/Target.h>
#include <span>


namespace kerf {

class Scene;
class Shader;
class AbstractContext;

class RenderSystem {
public:
    void scenePass(
        Scene* scene,
        int framebufferWidth,
        int framebufferHeight,
        Target output
    );

    void postPass(
        Scene* scene,
        int framebufferWidth,
        int framebufferHeight,
        Shader* shader,
        std::span<const Target> inputs,
        Target output
    );

    void present(
        AbstractContext& context,
        Scene* scene,
        int windowWidth,
        int windowHeight,
        Target color,
        PresentFit fit,
        Filter filter,
        const Target& screen // drawn to instead of the window when set
    );
};

} // namespace kerf
