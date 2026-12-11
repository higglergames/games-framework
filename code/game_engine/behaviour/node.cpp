#include "node.hpp"

namespace behaviour
{
    Node::Node(std::string name)
        : m_name(std::move(name))
    {
    }

    NodeStatus Node::tick(const tick_context& context)
    {
        if (!m_running)
        {
            on_start(context);
        }

        const NodeStatus status = on_tick(context);

        m_running     = status == NodeStatus::Running;
        m_last_status = status;

        if (!m_running)
        {
            on_finish(context, status);
        }

        return status;
    }

    void Node::abort()
    {
        if (!m_running)
        {
            return;
        }

        on_abort();

        m_running = false;
        m_last_status.reset();
    }

    bool Node::running() const
    {
        return m_running;
    }

    std::optional<NodeStatus> Node::last_status() const
    {
        return m_last_status;
    }

    const std::string& Node::name() const
    {
        return m_name;
    }

    void Node::on_start(const tick_context&)
    {
    }

    void Node::on_finish(const tick_context&, NodeStatus)
    {
    }

    void Node::on_abort()
    {
    }
}
