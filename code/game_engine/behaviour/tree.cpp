#include "tree.hpp"

namespace behaviour
{
    Tree::Tree(std::string name)
        : m_name(std::move(name))
    {
    }

    NodeStatus Tree::tick(const std::chrono::duration<float> elapsed)
    {
        if (!m_root)
        {
            return NodeStatus::Failure;
        }

        m_time += elapsed;

        return m_root->tick({ .blackboard = m_blackboard, .elapsed = elapsed, .time = m_time });
    }

    void Tree::abort()
    {
        if (m_root)
        {
            m_root->abort();
        }
    }

    Blackboard& Tree::blackboard()
    {
        return m_blackboard;
    }

    const Blackboard& Tree::blackboard() const
    {
        return m_blackboard;
    }

    Node* Tree::root()
    {
        return m_root.get();
    }

    const Node* Tree::root() const
    {
        return m_root.get();
    }

    const std::string& Tree::name() const
    {
        return m_name;
    }

    std::chrono::duration<double> Tree::time() const
    {
        return m_time;
    }
}
