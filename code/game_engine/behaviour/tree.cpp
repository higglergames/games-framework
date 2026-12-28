#include "tree.hpp"

namespace behaviour
{
    Tree::Tree(std::string name)
        : m_name(std::move(name))
    {
    }

    node_status Tree::tick(const std::chrono::duration<float> elapsed)
    {
        if (!m_root)
        {
            return node_status::failure;
        }

        // A time that isn't a number would make every later comparison with the tree's time false, stopping its
        // waits and cooldowns for good, and a negative one would turn its time back. Either is a caller's mistake,
        // so the tick goes on as if no time had passed.
        const std::chrono::duration<float> step = std::isfinite(elapsed.count()) && elapsed.count() > 0.0f ? elapsed : std::chrono::duration<float>::zero();

        m_time += step;

        return m_root->tick({ .blackboard = m_blackboard, .elapsed = step, .time = m_time });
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
