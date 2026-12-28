#include "action_node.hpp"

namespace behaviour
{
    FunctionAction::FunctionAction(std::string name, function action)
        : ActionNode(std::move(name))
        , m_action(std::move(action))
    {
        if (!m_action)
        {
            throw std::runtime_error(std::format("The action '{}' needs a function", this->name()));
        }
    }

    node_status FunctionAction::on_tick(const tick_context& context)
    {
        return m_action(context);
    }

    Wait::Wait(std::string name, const settings& settings)
        : ActionNode(std::move(name))
        , m_settings(settings)
    {
    }

    void Wait::on_start(const tick_context& context)
    {
        m_started = context.time;
    }

    node_status Wait::on_tick(const tick_context& context)
    {
        return context.time - m_started >= m_settings.duration ? node_status::success : node_status::running;
    }
}
