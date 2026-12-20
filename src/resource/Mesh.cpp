#include <kerf/resource/Mesh.h>

#include <kerf/shared/Files.h>
#include <kerf/shared/Const.h>

#include <sstream>
#include <utility>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>


namespace kerf {

// ------------------------------------
// Mesh
// ------------------------------------

Mesh::Mesh(const std::string& meshName, const std::string& objPath) : name(meshName)
{
    init(objPath);
}

Mesh::Mesh(const std::string& meshName, const char* objSrc, const char* label) : name(meshName)
{
    loadFromObjSource(objSrc, label);
}

Mesh::~Mesh()
{
    destroy();
}

void Mesh::swap(Mesh& other) noexcept
{
    std::swap(vao, other.vao);
    std::swap(posBuf, other.posBuf);
    std::swap(norBuf, other.norBuf);
    std::swap(texBuf, other.texBuf);
    std::swap(baryBuf, other.baryBuf);
    std::swap(vertCount, other.vertCount);
    std::swap(hasNor, other.hasNor);
    std::swap(hasTex, other.hasTex);
    std::swap(name, other.name);
    std::swap(vertices, other.vertices);
}

void Mesh::init(const std::string& objPath)
{
    const std::string resolved = Files::resolvePath(objPath);
    const std::string source = Files::readTextFile(resolved);
    loadFromObjSource(source.c_str(), resolved.c_str());
}

void Mesh::loadFromObjSource(const char* objSrc, const char* label)
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warnStr, errStr;

    std::istringstream in(objSrc);
    const int rc = tinyobj::LoadObj(&attrib, &shapes, &materials, &warnStr, &errStr, &in, nullptr);
    if (!rc)
    {
        throw std::runtime_error(ANSI_RED + "[ObjServer] " + label + " failed to load!" + errStr + ANSI_RESET);
    }

    // copy vertices to CPU storage
    for (size_t i = 0; i < attrib.vertices.size(); i += 3)
    {
        vertices.push_back(glm::vec3(
            attrib.vertices[i + 0], 
            attrib.vertices[i + 1], 
            attrib.vertices[i + 2]
        ));
    }

    // barycentrics
    static const float bary[3][3] = {
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}
    };

    // load mesh buffers
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> textureCoords;
    std::vector<float> barycentrics;

    for(size_t s = 0; s < shapes.size(); s++) 
    {
        size_t index_offset = 0;
        for(size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++) 
        {
            size_t fv = shapes[s].mesh.num_face_vertices[f];
            for(size_t v = 0; v < fv; v++) 
            {
                // vertices always need position
                tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];
                positions.push_back(attrib.vertices[3 * idx.vertex_index + 0]);
                positions.push_back(attrib.vertices[3 * idx.vertex_index + 1]);
                positions.push_back(attrib.vertices[3 * idx.vertex_index + 2]);

                // one barycentric corner per vertex of the triangle
                const size_t corner = v % 3;
                barycentrics.push_back(bary[corner][0]);
                barycentrics.push_back(bary[corner][1]);
                barycentrics.push_back(bary[corner][2]);

                // add normals if they exist
                if(!attrib.normals.empty() && idx.normal_index >= 0)
                {
                    normals.push_back(attrib.normals[3 * idx.normal_index + 0]);
                    normals.push_back(attrib.normals[3 * idx.normal_index + 1]);
                    normals.push_back(attrib.normals[3 * idx.normal_index + 2]);
                }

                // add texture coords if they exist
                if (!attrib.texcoords.empty())
                {
                    textureCoords.push_back(attrib.texcoords[2 * idx.texcoord_index + 0]);
                    textureCoords.push_back(attrib.texcoords[2 * idx.texcoord_index + 1]);
                }
            }
            index_offset += fv;
        }
    }

    // generate normals if they don't exist
    if (normals.empty() && positions.size() >= 9)
    {
        for (size_t i = 0; i + 8 < positions.size(); i += 9)
        {
            const glm::vec3 a(positions[i], positions[i + 1], positions[i + 2]);
            const glm::vec3 b(positions[i + 3], positions[i + 4], positions[i + 5]);
            const glm::vec3 c(positions[i + 6], positions[i + 7], positions[i + 8]);
            const glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
            for (int k = 0; k < 3; ++k)
            {
                normals.push_back(n.x);
                normals.push_back(n.y);
                normals.push_back(n.z);
            }
        }
    }

    // Generate and bind VAO first
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Position — always attribute location 0
    glGenBuffers(1, &posBuf);
    glBindBuffer(GL_ARRAY_BUFFER, posBuf);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(float), positions.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*) 0);
 
    // Count vertices NOTE assumes triangle mesh
    vertCount = (int)(positions.size() / 3);

    // Normals — attribute location 1
    if (!normals.empty()) 
    {
        glGenBuffers(1, &norBuf);
        glBindBuffer(GL_ARRAY_BUFFER, norBuf);
        glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*) 0);
        hasNor = true;
    }

    // Tex coords — attribute location 2
    if (!textureCoords.empty()) 
    {
        glGenBuffers(1, &texBuf);
        glBindBuffer(GL_ARRAY_BUFFER, texBuf);
        glBufferData(GL_ARRAY_BUFFER, textureCoords.size() * sizeof(float), textureCoords.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*) 0);
        hasTex  = true;
    }

    // Barycentrics — attribute location 3
    glGenBuffers(1, &baryBuf);
    glBindBuffer(GL_ARRAY_BUFFER, baryBuf);
    glBufferData(GL_ARRAY_BUFFER, barycentrics.size() * sizeof(float), barycentrics.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 0, (void*) 0);

    glBindVertexArray(0); // unbind — state is now saved inside the VAO
}

void Mesh::destroy()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &posBuf);

    if (hasNor) 
    {
        glDeleteBuffers(1, &norBuf);
    }

    if (hasTex) 
    {
        glDeleteBuffers(1, &texBuf);
    }

    glDeleteBuffers(1, &baryBuf);
}

void Mesh::draw() const
{
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertCount);
    glBindVertexArray(0);
}

const std::vector<glm::vec3>& Mesh::getVertices() const
{
    return vertices;
}

} // namespace kerf