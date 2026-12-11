#include "blackboard.hpp"

namespace behaviour
{
    bool Blackboard::contains(const std::string_view key) const
    {
        return m_values.contains(key);
    }

    void Blackboard::erase(const std::string_view key)
    {
        if (const auto found = m_values.find(key); found != m_values.end())
        {
            m_values.erase(found);
        }
    }

    void Blackboard::clear()
    {
        m_values.clear();
    }

    std::size_t Blackboard::key_hash::operator()(const std::string_view key) const
    {
        return std::hash<std::string_view> { }(key);
    }
}
