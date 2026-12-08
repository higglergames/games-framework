#include "composite_node.hpp"

namespace behaviour
{
    std::span<const std::unique_ptr<Node>> CompositeNode::children() const
    {
        return m_children;
    }

    void CompositeNode::on_abort()
    {
        abort_from(0);
    }

    void CompositeNode::abort_from(const std::size_t first)
    {
        for (std::size_t index = first; index < m_children.size(); ++index)
        {
            m_children[index]->abort();
        }
    }
}
