#include <kerf/engine/render/material/AbstractModel.h>
#include <kerf/engine/render/material/Material.h>
#include <kerf/engine/resource/ShaderServer.h>
#include <kerf/engine/resource/ObjServer.h>
#include <kerf/engine/resource/Texture.h>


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

void AbstractModel::draw(
    const glm::mat4& viewProjection,
    const glm::mat4& modelMatrix,
    std::optional<float> layer
) {
    if (!getMesh()) {
        return;
    }

    bool is2d = layer.has_value();

    // bind shader 
    Shader* shader;
    if (getShader()) 
    {
        shader = getShader();
    } 
    else if (is2d) 
    {
        shader = ShaderServer::getShader("default2d");
    } 
    else 
    {
        shader = ShaderServer::getShader("default3d");
    }
    shader->bind();


    // upload uniforms
    shader->setUniform("uViewProjection", viewProjection);
    shader->setUniform("uModel", modelMatrix);
    shader->setUniform("uColor", color);

    if (is2d) 
    {
        shader->setUniform("uLayer", layer.value());
    }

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
