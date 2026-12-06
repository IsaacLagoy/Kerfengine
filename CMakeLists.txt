cmake_minimum_required(VERSION 3.20)

project(kerfengine CXX C)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(KERF_IS_TOP_LEVEL ON)
else()
    set(KERF_IS_TOP_LEVEL OFF)
endif()

option(KERF_BUILD_EXAMPLES "Build Kerfengine demo executables" ${KERF_IS_TOP_LEVEL})
option(KERF_USE_SYSTEM_GLAD "Use a host-provided GLAD instead of vendored glad.c" OFF)
option(KERF_BUILD_AUDIO_TOOLS "Fetch libogg and libvorbis to build kerf_oggenc for kerf_convert_audio" ON)
option(KERF_ENABLE_SANITIZERS
    "Instrument with AddressSanitizer and UndefinedBehaviorSanitizer (runtime leaks and UB)"
    OFF
)

if(KERF_IS_TOP_LEVEL AND NOT CMAKE_CONFIGURATION_TYPES)
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Choose the type of build." FORCE)
    endif()
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        Debug Release RelWithDebInfo MinSizeRel
    )
endif()

if(KERF_ENABLE_SANITIZERS AND CMAKE_BUILD_TYPE STREQUAL "Release")
    message(WARNING
        "KERF_ENABLE_SANITIZERS with CMAKE_BUILD_TYPE=Release is slower and can hide bugs; prefer Debug or RelWithDebInfo"
    )
endif()

function(kerf_apply_warning_flags target_name)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wnull-dereference
        )
    endif()
endfunction()

function(kerf_apply_sanitizer_flags target_name)
    if(NOT KERF_ENABLE_SANITIZERS)
        return()
    endif()
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "KERF_ENABLE_SANITIZERS requires Clang or GCC")
    endif()
    set(_visibility PRIVATE)
    if(ARGC GREATER 1)
        set(_visibility ${ARGV1})
    endif()
    set(_kerf_sanitizer_flags
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    target_compile_options(${target_name} ${_visibility} ${_kerf_sanitizer_flags})
    target_link_options(${target_name} ${_visibility} ${_kerf_sanitizer_flags})
endfunction()

if(KERF_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    # clangd looks next to the source tree, not in the build directory.
    file(CREATE_LINK
        "${CMAKE_BINARY_DIR}/compile_commands.json"
        "${CMAKE_SOURCE_DIR}/compile_commands.json"
        SYMBOLIC
    )
endif()

find_package(OpenGL REQUIRED)

include(FetchContent)

# always fetch so binaries never link to system copies of glfw or glm
if(NOT TARGET glfw)
    message(STATUS "Fetching glfw 3.4")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

if(NOT TARGET glm::glm)
    message(STATUS "Fetching glm 1.0.1")
    set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glm)
endif()

# --------------------------------------------------
# Library sources (nested src/ files; top-level src/*.cpp are demos)
# --------------------------------------------------

file(GLOB TOP_LEVEL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

set(KERF_SOURCES
    src/engine/Engine.cpp
    src/engine/input/Keyboard.cpp
    src/engine/input/Mouse.cpp
    src/engine/node/Button.cpp
    src/engine/node/Drag.cpp
    src/engine/node/drop/AccordionLayout.cpp
    src/engine/node/drop/Drop.cpp
    src/engine/node/drop/DropAccordion.cpp
    src/engine/node/drop/DropBase.cpp
    src/engine/node/drop/PullBack.cpp
    src/engine/node/drop/StickyDrop.cpp
    src/engine/node/drop/StickyDropAccordion.cpp
    src/engine/node/Model.cpp
    src/engine/node/Model3d.cpp
    src/engine/node/Node.cpp
    src/engine/node/Node2d.cpp
    src/engine/node/Node3d.cpp
    src/engine/node/RigidBody.cpp
    src/engine/node/Textbox.cpp
    src/engine/physics/Solver.cpp
    src/engine/physics/collision/Collider2D.cpp
    src/engine/physics/collision/ColliderPolygon2DMesh.cpp
    src/engine/render/buffer/FrameBuffer.cpp
    src/engine/render/pipeline/Target.cpp
    src/engine/render/pipeline/TargetSize.cpp
    src/engine/render/pipeline/RenderPasses.cpp
    src/engine/render/camera/Camera.cpp
    src/engine/render/context/Context.cpp
    src/engine/render/context/GLState.cpp
    src/engine/render/material/AbstractModel.cpp
    src/engine/render/material/Material.cpp
    src/engine/resource/Font.cpp
    src/engine/resource/FontServer.cpp
    src/engine/resource/Mesh.cpp
    src/engine/resource/ObjServer.cpp
    src/engine/resource/ShaderServer.cpp
    src/engine/resource/Sound.cpp
    src/engine/resource/SoundServer.cpp
    src/engine/resource/Texture.cpp
    src/engine/resource/TextureServer.cpp
    src/engine/scene/InputScope.cpp
    src/engine/scene/Scene.cpp
    src/engine/text/TextLayout.cpp
)

add_library(kerf STATIC ${KERF_SOURCES})
add_library(kerf::kerf ALIAS kerf)

target_compile_features(kerf PUBLIC cxx_std_20)

# --------------------------------------------------
# GLAD: Kerfengine owns vendored GLAD unless KERF_USE_SYSTEM_GLAD=ON.
# Hosts must not compile another glad.c when linking kerf::kerf / kerf::glad.
# --------------------------------------------------
if(KERF_USE_SYSTEM_GLAD)
    if(TARGET glad::glad)
        set(KERF_GLAD_TARGET glad::glad)
    elseif(TARGET glad)
        set(KERF_GLAD_TARGET glad)
    else()
        find_package(glad CONFIG REQUIRED)
        if(TARGET glad::glad)
            set(KERF_GLAD_TARGET glad::glad)
        elseif(TARGET glad)
            set(KERF_GLAD_TARGET glad)
        else()
            message(FATAL_ERROR "KERF_USE_SYSTEM_GLAD is ON but no glad or glad::glad target was found")
        endif()
    endif()
    target_link_libraries(kerf PUBLIC ${KERF_GLAD_TARGET})
    target_compile_definitions(kerf PUBLIC GLFW_INCLUDE_NONE)
else()
    add_library(kerf_glad STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/src/glad.c"
    )
    add_library(kerf::glad ALIAS kerf_glad)
    target_include_directories(kerf_glad PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include"
    )
    target_compile_definitions(kerf_glad PUBLIC GLFW_INCLUDE_NONE)
    target_link_libraries(kerf PUBLIC kerf_glad)
endif()

# --------------------------------------------------
# miniaudio: compiled on its own so engine warning flags don't apply to it.
# --------------------------------------------------
# built with stb_vorbis so Ogg Vorbis files decode
add_library(kerf_miniaudio STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/external/miniaudio/miniaudio_vorbis.c"
)
add_library(kerf::miniaudio ALIAS kerf_miniaudio)
target_include_directories(kerf_miniaudio SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/external/miniaudio"
)
find_package(Threads REQUIRED)
target_link_libraries(kerf_miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX AND NOT APPLE)
    target_link_libraries(kerf_miniaudio PUBLIC m)
endif()
kerf_apply_sanitizer_flags(kerf_miniaudio PRIVATE)
target_link_libraries(kerf PRIVATE kerf_miniaudio)

# --------------------------------------------------
# Audio tools: kerf_oggenc and kerf_convert_audio
# --------------------------------------------------
include(cmake/KerfAudio.cmake)

# --------------------------------------------------
# Embed shaders, meshes, and images
# --------------------------------------------------
# Shaders
file(GLOB KERF_SHADER_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag"
)
set(KERF_EMBEDDED_SHADER_H "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedShaders.h")
set(KERF_EMBEDDED_SHADER_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedShaders.cpp")
add_custom_command(
    OUTPUT "${KERF_EMBEDDED_SHADER_H}" "${KERF_EMBEDDED_SHADER_CPP}"
    COMMAND ${CMAKE_COMMAND}
        -DINPUT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/shaders
        -DEXTENSIONS=vert,frag
        -DOUT_H=${KERF_EMBEDDED_SHADER_H}
        -DOUT_CPP=${KERF_EMBEDDED_SHADER_CPP}
        -DHEADER_NAME=EmbeddedShaders.h
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedText.cmake
    DEPENDS ${KERF_SHADER_FILES} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedText.cmake
    COMMENT "Embedding GLSL shaders"
    VERBATIM
)

# Meshes
file(GLOB KERF_MESH_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/mesh/*.obj"
)
set(KERF_EMBEDDED_MESH_H "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedMeshes.h")
set(KERF_EMBEDDED_MESH_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedMeshes.cpp")
add_custom_command(
    OUTPUT "${KERF_EMBEDDED_MESH_H}" "${KERF_EMBEDDED_MESH_CPP}"
    COMMAND ${CMAKE_COMMAND}
        -DINPUT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/resources/mesh
        -DEXTENSIONS=obj
        -DOUT_H=${KERF_EMBEDDED_MESH_H}
        -DOUT_CPP=${KERF_EMBEDDED_MESH_CPP}
        -DHEADER_NAME=EmbeddedMeshes.h
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedText.cmake
    DEPENDS ${KERF_MESH_FILES} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedText.cmake
    COMMENT "Embedding OBJ meshes"
    VERBATIM
)

# Images
set(KERF_WHITE_PNG "${CMAKE_CURRENT_SOURCE_DIR}/resources/image/white.png")
set(KERF_EMBEDDED_IMAGE_H "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedImages.h")
set(KERF_EMBEDDED_IMAGE_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/EmbeddedImages.cpp")
add_custom_command(
    OUTPUT "${KERF_EMBEDDED_IMAGE_H}" "${KERF_EMBEDDED_IMAGE_CPP}"
    COMMAND ${CMAKE_COMMAND}
        -DINPUT_FILE=${KERF_WHITE_PNG}
        -DOUT_H=${KERF_EMBEDDED_IMAGE_H}
        -DOUT_CPP=${KERF_EMBEDDED_IMAGE_CPP}
        -DHEADER_NAME=EmbeddedImages.h
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedBinary.cmake
    DEPENDS ${KERF_WHITE_PNG} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedBinary.cmake
    COMMENT "Embedding white.png"
    VERBATIM
)

target_sources(kerf PRIVATE
    "${KERF_EMBEDDED_SHADER_CPP}"
    "${KERF_EMBEDDED_MESH_CPP}"
    "${KERF_EMBEDDED_IMAGE_CPP}"
)

target_include_directories(kerf
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/external"
        "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

kerf_apply_warning_flags(kerf)
# PUBLIC so executables that link kerf inherit ASan/UBSan compile and link flags.
kerf_apply_sanitizer_flags(kerf PUBLIC)
if(TARGET kerf_glad)
    kerf_apply_sanitizer_flags(kerf_glad PRIVATE)
endif()

target_link_libraries(kerf PUBLIC
    glfw
    OpenGL::GL
    glm::glm
)

# --------------------------------------------------
# Demo executables (top-level src/*.cpp)
# --------------------------------------------------

if(KERF_BUILD_EXAMPLES)
    set(KERF_EXAMPLE_TARGETS)
    foreach(SRC_FILE ${TOP_LEVEL_SOURCES})
        get_filename_component(EXE_NAME ${SRC_FILE} NAME_WE)
        add_executable(${EXE_NAME} ${SRC_FILE})
        target_link_libraries(${EXE_NAME} PRIVATE kerf)
        kerf_apply_warning_flags(${EXE_NAME})
        add_custom_command(TARGET ${EXE_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${CMAKE_CURRENT_SOURCE_DIR}/resources"
                    "$<TARGET_FILE_DIR:${EXE_NAME}>/resources"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
                    "$<TARGET_FILE_DIR:${EXE_NAME}>/shaders"
            COMMENT "Copying resources and shaders next to ${EXE_NAME}"
        )
        list(APPEND KERF_EXAMPLE_TARGETS ${EXE_NAME})
    endforeach()

    add_custom_target(kerf_examples)
    if(KERF_EXAMPLE_TARGETS)
        add_dependencies(kerf_examples ${KERF_EXAMPLE_TARGETS})
    endif()
endif()
