#include <kerf/scene/InputScope.h>
#include <kerf/node/Node3d.h>


namespace kerf {

void InputScope::add(const Node3d* node)
{
    if (node)
    {
        roots.insert(node);
    }
}

void InputScope::remove(const Node3d* node)
{
    roots.erase(node);
}

void InputScope::clear()
{
    roots.clear();
}

bool InputScope::contains(const Node3d* node) const
{
    for (const Node3d* current = node; current != nullptr; current = current->getParent())
    {
        if (roots.contains(current))
        {
            return true;
        }
    }
    return false;
}

} // namespace kerf
