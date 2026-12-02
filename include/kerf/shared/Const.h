#pragma once

#include <limits>
#include <string>

namespace kerf {

// ANSI escape codes for colored text printing
inline const std::string ANSI_RESET = "\033[0m";
inline const std::string ANSI_RED = "\033[31m";
inline const std::string ANSI_GREEN = "\033[32m";
inline const std::string ANSI_YELLOW = "\033[33m";

// Math const
constexpr float INFINITY_FLOAT = std::numeric_limits<float>::infinity();

} // namespace kerf
