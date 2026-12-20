#include "RenderPasses.h"

#include <kerf/node/camera/AbstractCamera.h>
#include <kerf/render/interface/AbstractContext.h>
#include <kerf/render/shared/Viewport.h>
#include <kerf/render/mesh/MeshServer.h>
#include <kerf/render/shader/ShaderServer.h>
#include <kerf/scene/Scene.h>
#include <kerf/shared/Const.h>

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <stdexcept>


namespace kerf {

namespace {

void drawFullscreen()
{
    const GLboolean depth = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blend = glIsEnabled(GL_BLEND);
    const GLboolean msaa = glIsEnabled(GL_MULTISAMPLE);
    if (depth) 
    {
        glDisable(GL_DEPTH_TEST);
    }

    if (blend) 
    {
        glDisable(GL_BLEND);
    }

    if (msaa) 
    {
        glDisable(GL_MULTISAMPLE);
    }

    MeshServer::getMesh("unit")->draw();
    if (depth) 
    {
        glEnable(GL_DEPTH_TEST);
    }

    if (blend) 
    {
        glEnable(GL_BLEND);
    }

    if (msaa) 
    {
        glEnable(GL_MULTISAMPLE);
    }
}

void bindCameraUniforms(Shader* shader, Scene* scene, const Viewport& viewport)
{
    const AbstractCamera* camera = scene ? scene->getCamera() : nullptr;
    if (!camera) 
    {
        return;
    }

    const GLuint program = shader->getProgramID();
    const GLint invLoc = glGetUniformLocation(program, "uInvProjection");
    if (invLoc >= 0)
    {
        const glm::mat4 invProjection = glm::inverse(camera->getProjection().getMatrix(viewport));
        glUniformMatrix4fv(invLoc, 1, GL_FALSE, glm::value_ptr(invProjection));
    }

    const GLint nearLoc = glGetUniformLocation(program, "uNear");
    if (nearLoc >= 0) 
    {
        glUniform1f(nearLoc, camera->getProjection().getNear());
    }

    const GLint farLoc = glGetUniformLocation(program, "uFar");
    if (farLoc >= 0) {
        glUniform1f(farLoc, camera->getProjection().getFar());
    }
}

} // namespace

void RenderSystem::scenePass(
    Scene* scene,
    Viewport& viewport,
    int framebufferWidth,
    int framebufferHeight,
    Target output
) {
    if (!scene) 
    {
        return;
    }

    if (!output)
    {
        throw std::runtime_error(ANSI_RED + "[Engine] scenePass requires an output target" + ANSI_RESET);
    }

    // Scene::draw throws too, but by then the output is bound and blending is off
    if (!scene->getCamera())
    {
        throw std::runtime_error(ANSI_RED + "[Engine] scenePass requires a scene with a camera, see Scene::setCamera" + ANSI_RESET);
    }

    output.ensureSize(framebufferWidth, framebufferHeight);
    const bool fitHeight = output.size().mode == TargetSize::Mode::FitHeight;
    viewport.setSize(
        glm::ivec2(output.width(), output.height()),
        fitHeight ? Viewport::KeepDim::Height : Viewport::KeepDim::Width
    );

    output.beginOutput();

    const GLboolean blend = glIsEnabled(GL_BLEND);
    if (blend) {
        glDisable(GL_BLEND);
    }

    scene->draw(viewport);

    if (blend) 
    {
        glEnable(GL_BLEND);
    }
    output.endOutput();
}

void RenderSystem::postPass(
    Scene* scene,
    const Viewport& viewport,
    int framebufferWidth,
    int framebufferHeight,
    Shader* shader,
    std::span<const Target> inputs,
    Target output
) {
    if (!shader)
    {
        throw std::runtime_error(ANSI_RED + "[Engine] postPass has a null shader" + ANSI_RESET);
    }
    if (!output)
    {
        throw std::runtime_error(ANSI_RED + "[Engine] postPass requires an output target" + ANSI_RESET);
    }

    for (const Target& input : inputs)
    {
        input.ensureSize(framebufferWidth, framebufferHeight);
    }
    output.ensureSize(framebufferWidth, framebufferHeight);

    output.beginOutput();
    shader->bind();
    Target::bindSamplers(shader, inputs);
    bindCameraUniforms(shader, scene, viewport);
    drawFullscreen();
    output.endOutput();
}

void RenderSystem::present(
    AbstractContext& context,
    Viewport& viewport,
    int windowWidth,
    int windowHeight,
    Target color,
    PresentFit fit,
    Filter filter,
    const Target& screen
) {
    if (!color)
    {
        throw std::runtime_error(ANSI_RED + "[Engine] present requires a color target" + ANSI_RESET);
    }

    color.ensureSize(windowWidth, windowHeight);

    if (screen)
    {
        screen.ensureSize(windowWidth, windowHeight);
        screen.beginOutput();
    }
    else
    {
        context.bindBackBuffer();
    }

    GLfloat previousClear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClear);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(previousClear[0], previousClear[1], previousClear[2], previousClear[3]);

    int vpX = 0;
    int vpY = 0;
    int vpW = windowWidth;
    int vpH = windowHeight;
    if (fit == PresentFit::Letterbox || fit == PresentFit::Pillarbox)
    {
        const float srcW = static_cast<float>(std::max(1, color.width()));
        const float srcH = static_cast<float>(std::max(1, color.height()));
        const float srcAspect = srcW / srcH;
        if (fit == PresentFit::Letterbox)
        {
            vpW = windowWidth;
            vpH = std::max(1, static_cast<int>(windowWidth / srcAspect + 0.5f));
            vpY = (windowHeight - vpH) / 2;
        }
        else
        {
            vpH = windowHeight;
            vpW = std::max(1, static_cast<int>(windowHeight * srcAspect + 0.5f));
            vpX = (windowWidth - vpW) / 2;
        }
    }
    glViewport(vpX, vpY, vpW, vpH);

    // mouse coordinates have a top-left origin
    viewport.setScreenRect(glm::vec4(vpX, windowHeight - vpY - vpH, vpW, vpH));

    Shader* shader = ShaderServer::getShader("present");
    shader->bind();
    color.beginPresent(shader, filter);
    drawFullscreen();
    color.endPresent();

    if (screen)
    {
        screen.endOutput();
    }
    context.swapBuffers();
}

} // namespace kerf
