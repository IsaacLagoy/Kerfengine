#pragma once

#include <string>


namespace kerf {
class Node3d;
class Scene;
class Viewport;
}

namespace kerf::test {

/**
 * @brief The node tree as text, one node per line and children indented
 *
 * positions, layers, rotations and scales are in world space
 * px is where the node's center lands in the viewport's window
 */
std::string dumpScene(const Scene& scene, const Viewport& viewport);

// the same for one node and its children, without pixel positions
std::string dumpNode(const Node3d& node);

} // namespace kerf::test
