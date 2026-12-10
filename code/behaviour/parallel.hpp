#pragma once

#include "composite_node.hpp"

namespace behaviour
{
    // How many of a Parallel's children have to succeed, or fail, for it to. Like Sequence's "all" and Selector's
    // "one", RequireAll is met by no children and RequireOne isn't.
    enum class ParallelPolicy
    {
        RequireOne,
        RequireAll
    };

    // Runs all its children at once, ticking each one that hasn't finished on every tick, such as walking while
    // playing a sound. Children that finish aren't run again until the Parallel starts again. When it finishes,
    // the children still running are aborted.
    //
    // The failure policy is checked before the success one. So with no children, the defaults (all have to
    // succeed, one failing fails) make it succeed, like an empty Sequence, and RequireOne success with RequireAll
    // failure makes it fail, like an empty Selector. If neither policy is met, as with RequireOne for both, it
    // fails.
    class Parallel : public CompositeNode
    {
    public:
        struct settings
        {
            ParallelPolicy success { ParallelPolicy::RequireAll };
            ParallelPolicy failure { ParallelPolicy::RequireOne };
        };

        explicit Parallel(std::string name, const settings& settings = { });

    protected:
        void       on_start(const tick_context& context) override;
        NodeStatus on_tick(const tick_context& context) override;

    private:
        // Whether this many of the children meets the policy.
        [[nodiscard]] bool meets(ParallelPolicy policy, std::size_t count) const;

        settings m_settings;

        // How each child finished in this run, or nothing while it hasn't.
        std::vector<std::optional<NodeStatus>> m_results;
    };
}
