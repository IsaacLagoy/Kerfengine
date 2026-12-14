#include <kerf/render/gl/Context.h>
#include <kerf/render/shared/Window.h>
#include <kerf/shared/Const.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

namespace kerf {

namespace {

const char* errorName(GLenum error)
{
    switch (error)
    {
        case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
        default: return "unknown error";
    }
}

// takes every pending error so one failure does not repeat in the next check
std::string takeErrors()
{
    std::string errors;
    for (int i = 0; i < 16; ++i)
    {
        const GLenum error = glGetError();
        if (error == GL_NO_ERROR)
        {
            break;
        }
        errors += std::string(errors.empty() ? "" : ", ") + errorName(error);
    }
    return errors;
}

} // namespace

Context::Context(Window& window) : window(window)
{
    glfwMakeContextCurrent(window.getWindow());

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        throw std::runtime_error("Failed to load GLAD");
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // loading OpenGL can leave errors behind
    takeErrors();
}

void Context::bindBackBuffer()
{
    int width = 0;
    int height = 0;
    window.getFramebufferSize(width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
}

void Context::swapBuffers()
{
    if (window.isHeadless())
    {
        return;
    }

    glfwSwapBuffers(window.getWindow());
}

void Context::finish()
{
    glFinish();
}

void Context::checkErrors(const std::string& where)
{
    const std::string errors = takeErrors();
    if (!errors.empty())
    {
        throw std::runtime_error(ANSI_RED + "[Context] OpenGL error " + where + ": " + errors + ANSI_RESET);
    }
}

} // namespace kerf
