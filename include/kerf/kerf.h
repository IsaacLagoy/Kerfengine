#pragma once

// GLFW must not pull in the system OpenGL headers before GLAD.
#include <glad/glad.h>

// IWYU pragma: begin_exports

// shared
// #include <kerf/shared/Const.h>
// #include <kerf/shared/Files.h>
// #include <kerf/shared/Math.h>
// #include <kerf/shared/Structs.h>

// input
#include <kerf/input/Keyboard.h>
#include <kerf/input/Mouse.h>

// nodes
#include <kerf/node/Button.h>
#include <kerf/node/camera/AbstractCamera.h>
#include <kerf/node/camera/Camera2d.h>
#include <kerf/node/camera/Camera3d.h>
#include <kerf/node/camera/Projection.h>
#include <kerf/node/Drag.h>
#include <kerf/node/drop/DropBase.h>
#include <kerf/node/drop/Drop.h>
#include <kerf/node/drop/AccordionLayout.h>
#include <kerf/node/drop/DropAccordion.h>
#include <kerf/node/drop/PullBack.h>
#include <kerf/node/drop/StickyDrop.h>
#include <kerf/node/drop/StickyDropAccordion.h>
#include <kerf/node/model/Model2d.h>
#include <kerf/node/model/Model3d.h>
#include <kerf/node/Node2d.h>
#include <kerf/node/Node3d.h>
#include <kerf/node/Textbox.h>

// render
#include <kerf/render/buffer/FrameBuffer.h>
// don't add context
#include <kerf/render/material/Material.h>
#include <kerf/render/pipeline/Format.h>
#include <kerf/render/pipeline/PixelData.h>
#include <kerf/render/pipeline/Target.h>
#include <kerf/render/shared/Viewport.h>

// resources
#include <kerf/resource/Font.h>
#include <kerf/resource/FontServer.h>
#include <kerf/resource/Mesh.h>
#include <kerf/resource/MeshGeometry.h>
#include <kerf/resource/MeshGeometryServer.h>
#include <kerf/resource/ObjServer.h>
#include <kerf/resource/ShaderServer.h>
#include <kerf/resource/Sound.h>
#include <kerf/resource/SoundServer.h>
#include <kerf/resource/Texture.h>
#include <kerf/resource/TextureServer.h>

// scene
#include <kerf/scene/InputScope.h>
#include <kerf/scene/Scene.h>

// surfaces
#include <kerf/surface/Surface.h>

// text
// don't add text layout

// engine
#include <kerf/Engine.h>

// IWYU pragma: end_exports
