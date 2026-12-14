#pragma once

#include <glm/glm.hpp>

namespace kerf {

struct Face {
    glm::vec2 v1;
    glm::vec2 v2;
    glm::vec2 v3;
};

struct Ray {
    glm::vec3 origin;

    // unit length
    glm::vec3 direction;
};

} // namespace kerf
