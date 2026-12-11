#include "parallel.hpp"

namespace behaviour
{
    Parallel::Parallel(std::string name, const settings& settings)
        : CompositeNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Parallel::on_start(const tick_context&)
    {
        m_results.assign(children().size(), std::nullopt);
    }

    NodeStatus Parallel::on_tick(const tick_context& context)
    {
        const std::span<const std::unique_ptr<Node>> nodes = children();

        // Children added after it started.
        m_results.resize(nodes.size());

        std::size_t successes = 0;
        std::size_t failures  = 0;

        for (std::size_t index = 0; index < nodes.size(); ++index)
        {
            if (!m_results[index])
            {
                if (const NodeStatus status = nodes[index]->tick(context); status != NodeStatus::Running)
                {
                    m_results[index] = status;
                }
            }

            if (m_results[index] == NodeStatus::Success)
            {
                ++successes;
            }
            else if (m_results[index] == NodeStatus::Failure)
            {
                ++failures;
            }
        }

        // Failing is checked first, so a child failing is never hidden by another succeeding.
        if (meets(m_settings.failure, failures))
        {
            abort_from(0);
            return NodeStatus::Failure;
        }

        if (meets(m_settings.success, successes))
        {
            abort_from(0);
            return NodeStatus::Success;
        }

        // Everything finished without meeting either policy, such as one failing when all have to.
        if (successes + failures == nodes.size())
        {
            return NodeStatus::Failure;
        }

        return NodeStatus::Running;
    }

    bool Parallel::meets(const ParallelPolicy policy, const std::size_t count) const
    {
        if (policy == ParallelPolicy::RequireOne)
        {
            return count > 0;
        }

        // No children at all meets it, as with Sequence.
        return count == children().size();
    }
}
