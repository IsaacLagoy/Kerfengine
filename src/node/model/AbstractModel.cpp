#include <kerf/node/model/AbstractModel.h>
#include <kerf/render/material/Material.h>
#include <kerf/render/shader/ShaderServer.h>
#include <kerf/render/mesh/MeshServer.h>
#include <kerf/render/texture/Texture.h>


namespace kerf {

AbstractModel::AbstractModel() :
    mesh(nullptr),
    material(nullptr),
    shader(nullptr),
    color(glm::vec4(1.0f))
{}

AbstractModel::AbstractModel(Mesh* mesh, Material* material, Shader* shader) :
    mesh(mesh),
    material(material),
    shader(shader),
    color(glm::vec4(1.0f))
{}

void AbstractModel::draw(const glm::mat4& viewProjection, const glm::mat4& modelMatrix)
{
    if (!getMesh()) {
        return;
    }

    // bind shader, falling back to the engine's default
    Shader* shader = getShader() ? getShader() : ShaderServer::getShader("default");
    shader->bind();

    // upload uniforms
    shader->setUniform("uViewProjection", viewProjection);
    shader->setUniform("uModel", modelMatrix);
    shader->setUniform("uColor", color);

    // bind material uniforms
    Texture* albedo = getMaterial() ? getMaterial()->getAlbedo() : nullptr;
    if (albedo) 
    {
        glActiveTexture(GL_TEXTURE0);
        albedo->bind();
        shader->setUniform("uAlbedo", int32_t{0});
    }

    // upload uniforms
    for (const auto& [name, value] : uniforms)
    {
        shader->setUniform(name, value);
    }

    // draw :)
    getMesh()->draw();
}

void AbstractModel::setUniform(const std::string& name, const UniformType& value)
{
    uniforms[name] = value;
}

void AbstractModel::removeUniform(const std::string& name)
{
    uniforms.erase(name);
}

// getters
Mesh* AbstractModel::getMesh() const
{
    return mesh;
}

Material* AbstractModel::getMaterial() const
{
    return material;
}

Shader* AbstractModel::getShader() const
{
    return shader;
}

glm::vec4 AbstractModel::getColor() const
{
    return color;
}

const std::unordered_map<std::string, UniformType>& AbstractModel::getUniforms() const
{
    return uniforms;
}

// setters
void AbstractModel::setMesh(Mesh* mesh)
{
    this->mesh = mesh;
}

void AbstractModel::setMaterial(Material* material)
{
    this->material = material;
}

void AbstractModel::setShader(Shader* shader)
{
    this->shader = shader;
}

void AbstractModel::setColor(const glm::vec4& color)
{
    this->color = color;
}

}; // namespace kerf
