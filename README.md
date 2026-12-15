# Kerfengine

Requires CMake 3.20+, C++20, OpenGL, [GLFW](https://www.glfw.org/) (`glfw3` CMake package), and [GLM](https://github.com/g-truc/glm). Kerfengine is MIT licensed; see `LICENSE`.

## Usage

Add as a git submodule (or otherwise place the tree under your project) and link `kerf::kerf`. Examples stay off unless you turn them on.

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_game CXX)

add_subdirectory(third_party/Kerfengine)  # KERF_BUILD_EXAMPLES defaults OFF
add_executable(my_game main.cpp)
target_link_libraries(my_game PRIVATE kerf::kerf)
```

Kerfengine's CMake calls `find_package(OpenGL)`, `find_package(glfw3 CONFIG)`, and `find_package(glm)` itself. Make those packages visible the same way you would for any other CMake project (Homebrew, vcpkg, `CMAKE_PREFIX_PATH`, and so on).

In C++:

```cpp
#include <kerf/kerf.h>
```

Public headers include `<glad/glad.h>`. Linking `kerf::kerf` defines `GLFW_INCLUDE_NONE` so GLFW does not pull system OpenGL headers before GLAD. Do not compile another `glad.c` in the host; that duplicates `glad*` symbols. If the host already has GLAD, configure Kerfengine with `-DKERF_USE_SYSTEM_GLAD=ON` and provide a `glad` or `glad::glad` CMake target before `add_subdirectory`.

Default shaders, `unit.obj`, and `white.png` are embedded in the library. Extra demo assets on disk are only for the example programs.

## Nodes

Every node stores the same 3D transform. `Node3d` is the base class, and `Node2d` adds a 2D interface over the same data.

```cpp
Model2d* card = new Model2d(glm::vec2(0.5f, 0.0f), angle, glm::vec2(0.2f), color, mesh, material, shader);
card->setPosition(glm::vec2(1.0f, 0.0f)); // keeps the layer
card->setRadians(glm::radians(15.0f));    // around z
card->setLayer(2.0f);                     // another name for setZ
```

- **Layers add up:** a child's layer is relative to its parent, so use small offsets. A child on layer 0 draws over its parent.
- **2D nodes can tilt:** the 3D setters work on them too.

Nodes can be turned towards a point in world space, whatever their parents do:

```cpp
camera->lookat3d(glm::vec3(0.0f, 1.0f, 0.0f));                      // points -z at the target and stays upright
arrow->lookat3d(enemyPosition, glm::vec3(0.0f, 1.0f, 0.0f));        // for a mesh that points along y
ship->lookat2d(mousePosition);                                      // points the local x axis at the target
ship->lookat2d(mousePosition, glm::radians(90.0f));                 // for an image that points up
```

```cpp
Camera2d* camera = new Camera2d(OrthographicProjection(0.5f)); // zoom, the view is 2 / zoom wide (tall with TargetSize::fitHeight)
camera->setPosition(glm::vec2(1.0f, 0.0f));                    // keeps the layer
scene.addNode(camera);                                         // or player->addChild(camera) to follow the player
scene.setCamera(camera);
```

Params place it right away, the projection is the only field without a default:

```cpp
Camera3d* camera = new Camera3d({
    .position = glm::vec3(0.0f, -2.0f, 3.0f),
    .rotation = glm::angleAxis(glm::radians(30.0f), glm::vec3(1.0f, 0.0f, 0.0f)),
    .projection = PerspectiveProjection(glm::radians(60.0f)),
});
```

Like models, cameras come as `Camera2d` and `Camera3d`. Both work with every projection and share the rest through `AbstractCamera`, which is also what `scene.getCamera()` returns. Use its `getNode()` to move a camera of unknown type.

The camera is a node, so the scene owns it and it moves and turns with its parent. A scene can hold several and uses the one passed to `setCamera`.

- **Add it first:** `setCamera` throws if the camera is not in the scene.
- **Drawing needs a camera:** a scene can be made and updated without one, but `draw` and `scenePass` throw. That is also the case after the camera in use is deleted or leaves the scene. Buttons do not react without a camera.
- **Scale does not zoom:** the camera ignores its own scale, and a scaled or mirrored parent only moves it. Use the projection to zoom.
- **Children stay on screen:** nodes added to the camera move with it.

The camera keeps its own copy of the projection, so zooming and switching to perspective both set a new one:

```cpp
const PerspectiveProjection perspective(glm::radians(60.0f)); // fov of the width (height with TargetSize::fitHeight)
camera->setProjection(perspective);
camera->setLayer(perspective.getFramingZ(0.5f)); // layer 0 keeps the size it has with zoom 0.5
```

- **Perspective needs distance:** a camera that is not turned only sees what is below its z. One constructed with a perspective projection starts where layer 0 looks like zoom 1, but `setProjection` does not move it, and one constructed with params stays exactly where they say.
- **Other projections:** inherit from `Projection` and implement `clone`, `getMatrix` and `getFramingZ`.
- **Buttons work on every layer:** the scene tests them with the ray under the mouse, see [Surfaces](#surfaces).

The camera knows nothing about the window. The engine keeps the size of the rendered image and where it lands in the window in a `Viewport`, which is passed along whenever that matters:

```cpp
const glm::vec2 world = engine.getMouse().mouseWorld(*camera, engine.getViewport());
const glm::vec2 pixel = camera->worldToScreen(engine.getViewport(), world);
```

`mouseWorld` is on the z = 0 plane. These work at any depth, for both projections and for turned cameras:

```cpp
// everything under the mouse
const Ray ray = engine.getMouse().mouseRay(*camera, engine.getViewport());

// the point under the mouse, 5 in front of the camera
const glm::vec3 point = engine.getMouse().mouseWorld(*camera, engine.getViewport(), 5.0f);
```

The engine has one viewport, so when a frame has several scene passes, the mouse uses the size of the last one.

## Surfaces

A `Surface` is a 3d shape that rays can hit: `BoxSurface`, `SphereSurface`, `CapsuleSurface`, `CylinderSurface` or `MeshSurface`. It does not know where it is, the model matrix of a node places it:

```cpp
const CapsuleSurface surface(0.5f, 2.0f); // radius and full height, stands along y
const Ray ray = engine.getMouse().mouseRay(*camera, engine.getViewport());
if (const std::optional<RayHit> hit = surface.raycast(ray, node->getModelMatrix()))
{
    // hit->distance, hit->position and hit->normal are in world space
}
```

The triangles of a `MeshSurface` are stored in the `MeshGeometryServer`, separate from the meshes that are drawn, and have to stay there while a surface uses them:

```cpp
MeshGeometryServer::loadGeometry("rock", "resources/mesh/rock.obj");
const MeshSurface surface(MeshGeometryServer::getGeometry("rock"));
```

- **Flat shapes:** a `BoxSurface` without depth is a card and a `CylinderSurface` without height is a disc that faces y.
- **Meshes test every triangle** once the ray hits the box around them, so use a simple one for detailed models.

Buttons, drags and drops are hovered where their surface is. Surfaces never change, so many nodes can share one:

```cpp
const std::shared_ptr<const Surface> card = std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)); // the quad mesh
Drag* drag = new Drag({ .mesh = quad, .surface = card });

if (const std::optional<RayHit>& hit = drag->getMouseHit()) { /* where the mouse is on it */ }
```

- **Without a surface** a button is never hovered or clicked.
- **Drags stay on their layer** and move on the plane of their parent. While the mouse points past that plane, for example above the horizon, a held drag waits where it is.
- **The length of a `DropAccordion`** is set with `.length`, 2 by default like the quad. It does not follow the surface.
- **Buttons do not block each other**, every one under the mouse is hovered.

## Shaders

Kerfengine currently copies its shaders into the build folder and may override user haders using the same name

TODO add model custom uniform list

## Developer

Configure and build from the repo root. Out-of-source `build/` is the usual layout:

```bash
cmake -S . -B build
cmake --build build
```

A top-level configure with no `CMAKE_BUILD_TYPE` defaults to **RelWithDebInfo**. That builds the `kerf` library, vendored `kerf_glad`, the interactive demos under `tests/demos/` and the headless tests under `tests/functionality/`. After each demo links, `resources/` and `shaders/` are copied next to that binary. clangd gets a `compile_commands.json` symlink next to this source tree (top-level configures only).

### Testing

Tests run headless: no window, no dock icon, no sound and no real mouse or keyboard input.

```bash
tests/run.sh                    # build and run everything
tests/run.sh node               # tests with "node" in their name
tests/run.sh node "*drop*"      # only matching test cases
tests/run.sh --update textbox   # save the current images as the reference
tests/run.sh --scratch idea     # run tests/scratch/idea.cpp, which git ignores
```

`tests/functionality/<folder>/<name>_test.cpp` becomes the test `<folder>_<name>`. There is no list to update.

```cpp
#include "Harness.h"

using namespace kerf;
using namespace kerf::test;

TEST_CASE("a card follows the mouse")
{
    TestApp app({ .size = glm::ivec2(400, 300) });
    Drag* card = new Drag({
        .scale = glm::vec2(0.1f),
        .mesh = TestApp::quad(),
        .material = TestApp::white(),
        .surface = std::make_shared<BoxSurface>(glm::vec3(2.0f, 2.0f, 0.0f)),
    });
    card->setName("card");
    app.scene.addNode(card);

    app.mouse.drag(glm::vec2(0.0f), glm::vec2(0.5f, 0.2f)); // world positions
    CHECK(card->getWorldPosition() == near(glm::vec3(0.5f, 0.2f, 0.0f)));

    app.stepTo(1.0f);              // simulated seconds since the start
    app.capture("card");           // build/test-output/<test>/card.png
    app.checkGolden("card");       // compares with tests/golden/<test>/card.png
}
```

- **Prefer checks on state or a few pixels** (`app.pixel(world)`). Keep reference images for text, layout and shaders, and look at the image before saving it with `--update`.
- **`app.captureSheet("name", { 0.0f, 0.5f, 1.0f })`** puts several moments in one image.
- **`app.dump()`** lists the node tree with positions, layers, colors and input state. A failed test prints it and saves its last frame.
- **`app.onFrame`** runs game logic after each update, and **`app.onRender`** replaces the default passes.
- **A capture of a single flat color fails**, because it usually means nothing was drawn.

Outside of the tests, `Engine(width, height, { .headless = true })` gives the same mode. It throws on OpenGL errors after each pass, `engine.update(dt)` takes a fixed step, and `engine.readScreen()` returns what a window would show.

Window resizing by the user, the real cursor and audible sound are not covered, check those with the demos.

### Build types

Pass `-DCMAKE_BUILD_TYPE=...` on single-config generators (Ninja, Unix Makefiles). Clang/GCC map these roughly as:

| Type | Typical flags | Use for |
| --- | --- | --- |
| `Debug` | `-g`, no optimization | Stepping in a debugger |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` | Default here: fast enough with symbols |
| `Release` | `-O3 -DNDEBUG` | Shipping / timing (no sanitizers) |
| `MinSizeRel` | `-Os -DNDEBUG` | Size-constrained builds |

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel
```

On Xcode or Visual Studio, pick the configuration in the IDE or with `--config` instead of `CMAKE_BUILD_TYPE`.

Library and demo sources compile with `-Wall -Wextra -Wpedantic -Wnull-dereference`. Vendored GLAD is not built with those warning flags. `-Werror`, `-Wshadow`, `-Wconversion`, and `-Wsign-conversion` are not enabled yet; they currently fail on existing engine code.

### Sanitizers (leaks and undefined behavior)

These are **runtime** checks, not a compile-time proof of “no leaks.” Enable AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DKERF_ENABLE_SANITIZERS=ON
cmake --build build
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 ./build/main
```

Prefer `Debug` or `RelWithDebInfo` with sanitizers. `Release` plus sanitizers is allowed but slower and easier to miss bugs. Requires Clang or GCC. On Apple Clang, leak reports can be incomplete; Linux Clang/GCC (or Homebrew LLVM) is stricter. LeakSanitizer reports when the process **exits**, so you must run the instrumented binary.

`KERF_ENABLE_SANITIZERS` is **OFF** by default so hosts that `add_subdirectory` Kerfengine are not forced onto ASan.

Useful targets and options:

```bash
cmake --build build --target kerf            # library only
cmake --build build --target kerf_examples   # all demos
cmake --build build --target kerf_glad       # vendored GLAD

cmake -S . -B build -DKERF_BUILD_EXAMPLES=OFF
cmake -S . -B build -DKERF_BUILD_TESTS=OFF
cmake -S . -B build -DKERF_USE_OPENGL=OFF -DKERF_USE_VULKAN=ON   # not implemented yet
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DKERF_ENABLE_SANITIZERS=ON
```

`KERF_BUILD_EXAMPLES` and `KERF_BUILD_TESTS` default **ON** when this repo is the CMake source root and **OFF** when it is `add_subdirectory`. The compile-commands symlink is top-level only; example asset copies run whenever examples are built.

`KERF_USE_OPENGL` (**ON** by default) and `KERF_USE_VULKAN` pick the graphics API, turn on exactly one. Both are also C++ defines, so code for one API goes inside `#if defined(KERF_USE_OPENGL)` or `#if defined(KERF_USE_VULKAN)`.

```bash
find ../src ../include -type f -exec wc -l {} +
```

Notes about node transfer between scenes and between nodes

- Node trees must all have the same scene. If possible, remove the scene back reference entirely
- When a node is reparented or orphaned, it should keep all of its children.
- If a node is removed from a scene, it should not be deleted and take all of its children with it
- When a node is added to a scene, all of its children should be added to the respective linked lists. When it is removed, all of the children should be removed from the linked lists.
- Nodes should be able to exist without a scene in a hierarchy as normal
- For now, copy and move operators are disabled to make implementation easier

