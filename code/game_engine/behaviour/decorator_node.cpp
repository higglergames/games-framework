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

    node_status DecoratorNode::tick_child(const tick_context& context) const
    {
        return m_child ? m_child->tick(context) : node_status::failure;
    }

    void DecoratorNode::on_abort()
    {
        if (m_child)
        {
            m_child->abort();
        }
    }

    node_status Inverter::on_tick(const tick_context& context)
    {
        switch (tick_child(context))
        {
            case node_status::success: return node_status::failure;
            case node_status::failure: return node_status::success;
            case node_status::running: return node_status::running;
        }

        return node_status::failure;
    }

    node_status ForceSuccess::on_tick(const tick_context& context)
    {
        return tick_child(context) == node_status::running ? node_status::running : node_status::success;
    }

    node_status ForceFailure::on_tick(const tick_context& context)
    {
        return tick_child(context) == node_status::running ? node_status::running : node_status::failure;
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

    node_status Repeat::on_tick(const tick_context& context)
    {
        const node_status status = tick_child(context);

        if (status != node_status::success)
        {
            return status;
        }

        ++m_succeeded;

        // The child starts again on the next tick.
        return m_settings.count != 0 && m_succeeded >= m_settings.count ? node_status::success : node_status::running;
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

    node_status Retry::on_tick(const tick_context& context)
    {
        const node_status status = tick_child(context);

        if (status != node_status::failure)
        {
            return status;
        }

        ++m_failed;

        return m_settings.attempts != 0 && m_failed >= m_settings.attempts ? node_status::failure : node_status::running;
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

    node_status Timeout::on_tick(const tick_context& context)
    {
        // The deadline is checked before the child is ticked, so a child still running when time is up is
        // aborted without being ticked once more. On the first tick it isn't running yet and always gets its turn.
        if (const Node* const running_child = child(); running_child != nullptr && running_child->running() && context.time - m_started >= m_settings.duration)
        {
            on_abort();
            return node_status::failure;
        }

        return tick_child(context);
    }

    Cooldown::Cooldown(std::string name, const settings& settings)
        : DecoratorNode(std::move(name))
        , m_settings(settings)
    {
    }

    node_status Cooldown::on_tick(const tick_context& context)
    {
        m_last_tick = context.time;

        if (context.time < m_ready)
        {
            return node_status::failure;
        }

        const node_status status = tick_child(context);

        if (status != node_status::running)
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
