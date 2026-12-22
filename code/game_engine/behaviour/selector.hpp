#pragma once

#include "composite_node.hpp"

namespace behaviour
{
    // Tries its children one after the other until one succeeds, like "or": it succeeds as soon as one does, and
    // fails when they all have. Such as attacking if it can, else looking for the player, else patrolling,
    // with the most important first. With no children it fails, as "one of none" is false.
    class Selector : public CompositeNode
    {
    public:
        struct settings
        {
            // Tries the children from the first one again on every tick, rather than going on with the one
            // running, so a more important child that can run now takes over at once and the one that was
            // running is aborted, such as attacking as soon as the player shows up while patrolling. The abort comes
            // after the first tick of the child that takes over, as only that tick tells whether it can run.
            //
            // The children before the running one have finished, so each tick starts them again from the
            // beginning. Put only quick checks there, such as conditions, that finish in the tick they start. A
            // child that takes several ticks would start over on the tick after it fails and abort the child
            // after it, which would then only get one tick each time the first one fails.
            bool reactive { };
        };

        Selector(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_current { };
    };
}
