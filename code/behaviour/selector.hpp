#pragma once

#include "composite_node.hpp"

namespace behaviour
{
    // Tries its children one after the other until one succeeds, like "or": it succeeds as soon as one does, and
    // fails when they all have. Such as attacking if it can, else looking for the player, else patrolling,
    // with the most important first.
    class Selector : public CompositeNode
    {
    public:
        struct settings
        {
            // Tries the children from the first one again on every tick, rather than going on with the one
            // running, so a more important child that can run now takes over at once and the one that was
            // running is aborted, such as attacking as soon as the player shows up while patrolling.
            bool reactive { };
        };

        explicit Selector(std::string name, const settings& settings = { });

    protected:
        void       on_start(const tick_context& context) override;
        NodeStatus on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_current { };
    };
}
