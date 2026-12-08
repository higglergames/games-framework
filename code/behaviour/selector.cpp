#include "selector.hpp"

namespace behaviour
{
    Selector::Selector(std::string name, const settings& settings)
        : CompositeNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Selector::on_start(const tick_context&)
    {
        m_current = 0;
    }

    NodeStatus Selector::on_tick(const tick_context& context)
    {
        const std::span<const std::unique_ptr<Node>> nodes = children();

        for (std::size_t index = m_settings.reactive ? 0 : m_current; index < nodes.size(); ++index)
        {
            const NodeStatus status = nodes[index]->tick(context);

            if (status == NodeStatus::Failure)
            {
                continue;
            }

            // A later child may still be running from an earlier tick, when reactive.
            abort_from(index + 1);

            m_current = index;

            return status;
        }

        return NodeStatus::Failure;
    }
}
