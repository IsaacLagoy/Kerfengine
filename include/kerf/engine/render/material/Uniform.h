#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include <variant>


namespace kerf {

// any single value a shader uniform can hold
using UniformType = std::variant<
    bool,
    uint8_t,
    uint16_t,
    uint32_t,
    int8_t,
    int16_t,
    int32_t,
    float,
    glm::vec2,
    glm::vec3,
    glm::vec4,
    glm::mat4,
    glm::mat3,
    glm::mat2,
    glm::quat
>;

}; // namespace kerf
