#include "condition_node.hpp"

namespace behaviour
{
    node_status ConditionNode::on_tick(const tick_context& context)
    {
        return check(context) ? node_status::success : node_status::failure;
    }

    FunctionCondition::FunctionCondition(std::string name, function condition)
        : ConditionNode(std::move(name))
        , m_condition(std::move(condition))
    {
        if (!m_condition)
        {
            throw std::runtime_error(std::format("The condition '{}' needs a function", this->name()));
        }
    }

    bool FunctionCondition::check(const tick_context& context) const
    {
        return m_condition(context);
    }
}
