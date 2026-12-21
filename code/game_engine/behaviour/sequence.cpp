#include "sequence.hpp"

namespace behaviour
{
    Sequence::Sequence(std::string name, const settings& settings)
        : CompositeNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Sequence::on_start(const tick_context&)
    {
        m_current = 0;
    }

    node_status Sequence::on_tick(const tick_context& context)
    {
        const std::span<const std::unique_ptr<Node>> nodes = children();

        for (auto index = m_settings.reactive ? 0 : m_current; index < nodes.size(); ++index)
        {
            const auto status = nodes[index]->tick(context);

            if (status == node_status::success)
            {
                continue;
            }

            // A later child may still be running from an earlier tick, when reactive.
            abort_from(index + 1);

            m_current = index;

            return status;
        }

        return node_status::success;
    }
}
