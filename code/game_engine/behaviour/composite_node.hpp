#pragma once

#include "node.hpp"

namespace behaviour
{
    // A node with any number of children, which it runs in its own way, such as one after the other.
    class CompositeNode : public Node
    {
    public:
        using Node::Node;

        // Makes a child at the end, and returns it so its own children can be added. Not from inside a tick of the
        // tree, as this node may be going through its children then.
        template <typename T, typename... Arguments>
        T& add(Arguments&&... arguments)
        {
            auto node  = std::make_unique<T>(std::forward<Arguments>(arguments)...);
            T&   child = *node;

            m_children.push_back(std::move(node));

            return child;
        }

        [[nodiscard]] std::span<const std::unique_ptr<Node>> children() const;

    protected:
        // Aborts every child that is running.
        void on_abort() override;

        // Aborts the children from this one to the last that are running, such as the one a reactive node was
        // running before an earlier child changed its mind.
        void abort_from(std::size_t first);

    private:
        std::vector<std::unique_ptr<Node>> m_children;
    };
}
