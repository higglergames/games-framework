#pragma once

#include "node.hpp"

namespace behaviour
{
    // A question about the game, at the tips of the tree, such as whether the player is in sight: it succeeds
    // when the answer is yes and fails when it is no, at once, never running. Games derive their conditions from
    // it and override check.
    class ConditionNode : public Node
    {
    public:
        using Node::Node;

    protected:
        [[nodiscard]] virtual bool check(const tick_context& context) const = 0;

        node_status on_tick(const tick_context& context) final;
    };

    // A condition from a function, for small ones that don't need a class of their own.
    class FunctionCondition : public ConditionNode
    {
    public:
        using function = std::function<bool(const tick_context&)>;

        FunctionCondition(std::string name, function condition);

    protected:
        [[nodiscard]] bool check(const tick_context& context) const override;

    private:
        function m_condition;
    };
}
