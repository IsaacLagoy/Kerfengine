#include "SceneDump.h"

#include <kerf/kerf.h>

#include <cmath>
#include <iomanip>
#include <sstream>
#include <typeinfo>

#if defined(__GNUC__)
#include <cxxabi.h>
#include <cstdlib>
#endif


namespace kerf::test {

namespace {

// fixed decimals without a negative zero
std::string number(float value)
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << (std::abs(value) < 0.0005f ? 0.0f : value);
    return out.str();
}

template <glm::length_t L>
std::string vector(const glm::vec<L, float>& value)
{
    std::string out = "(";
    for (glm::length_t i = 0; i < L; ++i)
    {
        out += (i == 0 ? "" : ", ") + number(value[i]);
    }
    return out + ")";
}

// class name without its namespaces
std::string typeName(const Node3d& node)
{
    std::string name = typeid(node).name();
#if defined(__GNUC__)
    int status = 0;
    char* demangled = abi::__cxa_demangle(name.c_str(), nullptr, nullptr, &status);
    if (status == 0)
    {
        name = demangled;
    }
    std::free(demangled);
#endif
    const std::size_t scope = name.rfind("::");
    return scope == std::string::npos ? name : name.substr(scope + 2);
}

std::string label(const Node3d& node)
{
    return typeName(node) + (node.getName().empty() ? "" : " \"" + node.getName() + "\"");
}

void describe(std::ostream& out, const Node3d& node, const AbstractCamera* camera, const Viewport* viewport)
{
    const glm::vec3 position = node.getWorldPosition();
    const glm::vec3 scale = node.getWorldScale();
    const glm::vec3 angles = glm::degrees(glm::eulerAngles(node.getWorldRotation()));

    out << label(node) << "  pos " << vector(glm::vec2(position)) << "  layer " << number(position.z);

    // common values are left out to keep lines short
    if (glm::distance(scale, glm::vec3(1.0f)) > 0.0005f)
    {
        out << "  scale " << vector(scale);
    }
    if (std::abs(angles.x) > 0.05f || std::abs(angles.y) > 0.05f)
    {
        out << "  tilt " << vector(angles) << "deg";
    }
    else if (std::abs(angles.z) > 0.05f)
    {
        out << "  turn " << number(angles.z) << "deg";
    }
    if (camera && &camera->getNode() == &node)
    {
        out << "  [in use]";
    }
    else if (camera && viewport)
    {
        // only perspective gives points a w that is not 1
        const glm::mat4 viewProjection = camera->getProjection().getMatrix(*viewport) * camera->getView();
        if ((viewProjection * glm::vec4(position, 1.0f)).w <= 0.0f)
        {
            out << "  [behind camera]";
        }
        else
        {
            const glm::vec2 screen = camera->worldToScreen(*viewport, position);
            out << "  px (" << std::lround(screen.x) << ", " << std::lround(screen.y) << ")";
        }
    }

    const auto* textbox = dynamic_cast<const Textbox*>(&node);
    if (const auto* model = dynamic_cast<const AbstractModel*>(&node))
    {
        out << "  color " << vector(model->getColor());
        if (!model->getMesh() && !textbox)
        {
            out << "  [no mesh]";
        }
    }
    if (textbox)
    {
        std::string text;
        textbox->getString(text);
        out << "  text \"" << text << "\"";
    }

    // input state
    if (const auto* button = dynamic_cast<const Button*>(&node))
    {
        out << (button->getIsHovered() ? "  [hovered]" : "") << (button->getIsDown() ? "  [down]" : "");
        out << (button->getCollider().type == ColliderType::INVALID ? "  [no collider]" : "");
    }
    if (const auto* drag = dynamic_cast<const Drag*>(&node))
    {
        out << (drag->isLocked() ? "  [locked]" : "");
    }
    if (const auto* drop = dynamic_cast<const DropBase*>(&node))
    {
        out << (drop->isLocked() ? "  [locked]" : "");
    }

    // held drags
    if (const auto* drop = dynamic_cast<const Drop*>(&node); drop && drop->getDrag())
    {
        out << "  holds " << label(*drop->getDrag());
    }
    if (const auto* accordion = dynamic_cast<const DropAccordion*>(&node))
    {
        out << "  holds";
        for (const Drag* drag : accordion->getOrder())
        {
            out << " " << label(*drag) << (drag == accordion->getPending() ? " (pending)" : "");
        }
    }
    out << "\n";
}

void dumpTree(std::ostream& out, const Node3d& node, const AbstractCamera* camera, const Viewport* viewport, int depth)
{
    out << std::string(static_cast<std::size_t>(depth) * 2, ' ');
    describe(out, node, camera, viewport);
    for (std::size_t i = 0; i < node.getChildCount(); ++i)
    {
        dumpTree(out, *node.getChild(i), camera, viewport, depth + 1);
    }
}

int countNodes(const Node3d& node)
{
    int count = 1;
    for (std::size_t i = 0; i < node.getChildCount(); ++i)
    {
        count += countNodes(*node.getChild(i));
    }
    return count;
}

} // namespace

std::string dumpScene(const Scene& scene, const Viewport& viewport)
{
    const Node3d& root = *scene.getRoot();
    std::ostringstream out;
    out << "scene: " << countNodes(root) - 1 << " nodes, " << scene.getButtonCount() << " buttons";
    if (scene.getSelectedDrag())
    {
        out << ", dragging " << label(*scene.getSelectedDrag());
    }
    out << (scene.getInputScope() ? ", input scope set" : "") << (scene.getCamera() ? "" : ", no camera") << "\n";

    for (std::size_t i = 0; i < root.getChildCount(); ++i)
    {
        dumpTree(out, *root.getChild(i), scene.getCamera(), &viewport, 1);
    }
    return out.str();
}

std::string dumpNode(const Node3d& node)
{
    std::ostringstream out;
    dumpTree(out, node, nullptr, nullptr, 0);
    return out.str();
}

} // namespace kerf::test
