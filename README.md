# Kerfengine

Requires CMake 3.20+, C++20, OpenGL, [GLFW](https://www.glfw.org/) and [GLM](https://github.com/g-truc/glm). MIT licensed, see `LICENSE`.

## Usage

Place the tree under your project, for example as a git submodule, and link `kerf::kerf`:

```cmake
add_subdirectory(third_party/Kerfengine)
target_link_libraries(my_game PRIVATE kerf::kerf)
```

This program draws the built-in `unit` quad and points a camera at it:

```cpp
#include <kerf/kerf.h>

using namespace kerf;

int main()
{
    Engine engine(800, 600);
    Material material(TextureServer::getTexture("white"));
    Scene scene;

    Model3d* quad = new Model3d({
        .color = glm::vec4(1.0f, 0.5f, 0.2f, 1.0f),
        .mesh = MeshServer::getMesh("unit"),
        .material = &material,
    });
    scene.addNode(quad);

    Camera3d* camera = new Camera3d({
        .position = glm::vec3(1.0f, 1.0f, 2.0f),
        .projection = PerspectiveProjection(glm::radians(60.0f)),
    });
    camera->lookat3d(quad->getWorldPosition());
    scene.addNode(camera);
    scene.setCamera(camera);
    engine.setScene(&scene);

    Target color(TargetSize::fromScale(1.0f), Filter::Linear, {
        TargetPlane("uColor", Format::RGBA8, glm::vec4(0.1f, 0.1f, 0.1f, 1.0f), true),
    });

    while (!engine.shouldClose())
    {
        engine.update();
        engine.scenePass(color);
        engine.present(color);
    }
}
```
