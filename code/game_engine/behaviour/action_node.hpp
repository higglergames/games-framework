#pragma once

#include "node.hpp"

namespace behaviour
{
    // Something the game does, at the tips of the tree, such as walking somewhere or playing an animation. Games
    // derive their actions from it and override on_tick, which says Running until the action is done, and
    // on_start, on_finish and on_abort as they need.
    class ActionNode : public Node
    {
    public:
        using Node::Node;
    };

    // An action from a function, for small ones that don't need a class of their own.
    class FunctionAction : public ActionNode
    {
    public:
        using function = std::function<node_status(const tick_context&)>;

        FunctionAction(std::string name, function action);

    protected:
        node_status on_tick(const tick_context& context) override;

    private:
        function m_action;
    };

    // Runs for a time, then succeeds, such as standing guard for a moment between patrols.
    class Wait : public ActionNode
    {
    public:
        struct settings
        {
            std::chrono::duration<float> duration { 1.0f };
        };

        Wait(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings m_settings;

        std::chrono::duration<double> m_started { };
    };
}
