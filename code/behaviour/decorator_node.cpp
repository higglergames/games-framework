#include "decorator_node.hpp"

namespace behaviour
{
    Node* DecoratorNode::child()
    {
        return m_child.get();
    }

    const Node* DecoratorNode::child() const
    {
        return m_child.get();
    }

    NodeStatus DecoratorNode::tick_child(const tick_context& context)
    {
        return m_child ? m_child->tick(context) : NodeStatus::Failure;
    }

    void DecoratorNode::on_abort()
    {
        if (m_child)
        {
            m_child->abort();
        }
    }

    NodeStatus Inverter::on_tick(const tick_context& context)
    {
        switch (tick_child(context))
        {
            case NodeStatus::Success: return NodeStatus::Failure;
            case NodeStatus::Failure: return NodeStatus::Success;
            case NodeStatus::Running: return NodeStatus::Running;
        }

        return NodeStatus::Failure;
    }

    NodeStatus ForceSuccess::on_tick(const tick_context& context)
    {
        return tick_child(context) == NodeStatus::Running ? NodeStatus::Running : NodeStatus::Success;
    }

    NodeStatus ForceFailure::on_tick(const tick_context& context)
    {
        return tick_child(context) == NodeStatus::Running ? NodeStatus::Running : NodeStatus::Failure;
    }

    Repeat::Repeat(std::string name, const settings& settings)
        : DecoratorNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Repeat::on_start(const tick_context&)
    {
        m_succeeded = 0;
    }

    NodeStatus Repeat::on_tick(const tick_context& context)
    {
        const NodeStatus status = tick_child(context);

        if (status != NodeStatus::Success)
        {
            return status;
        }

        ++m_succeeded;

        // The child starts again on the next tick.
        return m_settings.count != 0 && m_succeeded >= m_settings.count ? NodeStatus::Success : NodeStatus::Running;
    }

    Retry::Retry(std::string name, const settings& settings)
        : DecoratorNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Retry::on_start(const tick_context&)
    {
        m_failed = 0;
    }

    NodeStatus Retry::on_tick(const tick_context& context)
    {
        const NodeStatus status = tick_child(context);

        if (status != NodeStatus::Failure)
        {
            return status;
        }

        ++m_failed;

        return m_settings.attempts != 0 && m_failed >= m_settings.attempts ? NodeStatus::Failure : NodeStatus::Running;
    }

    Timeout::Timeout(std::string name, const settings& settings)
        : DecoratorNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Timeout::on_start(const tick_context& context)
    {
        m_started = context.time;
    }

    NodeStatus Timeout::on_tick(const tick_context& context)
    {
        // The deadline is checked before the child is ticked, so a child still running when time is up is
        // aborted without being ticked once more. On the first tick it isn't running yet and always gets its turn.
        if (const Node* const running_child = child(); running_child != nullptr && running_child->running() && context.time - m_started >= m_settings.duration)
        {
            on_abort();
            return NodeStatus::Failure;
        }

        return tick_child(context);
    }

    Cooldown::Cooldown(std::string name, const settings& settings)
        : DecoratorNode(std::move(name))
        , m_settings(settings)
    {
    }

    NodeStatus Cooldown::on_tick(const tick_context& context)
    {
        m_last_tick = context.time;

        if (context.time < m_ready)
        {
            return NodeStatus::Failure;
        }

        const NodeStatus status = tick_child(context);

        if (status != NodeStatus::Running)
        {
            m_ready = context.time + m_settings.duration;
        }

        return status;
    }

    void Cooldown::on_abort()
    {
        // Only called while this node is running, which it is only while the child is.
        DecoratorNode::on_abort();

        m_ready = m_last_tick + m_settings.duration;
    }
}
