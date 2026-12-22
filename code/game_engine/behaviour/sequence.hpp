#pragma once

#include "composite_node.hpp"

namespace behaviour
{
    // Runs its children one after the other while they succeed, like "and": it succeeds when they all have, and
    // fails as soon as one fails. Such as walking to the door, opening it, then going through. With no children
    // it succeeds, as "all of none" is true.
    class Sequence : public CompositeNode
    {
    public:
        struct settings
        {
            // Checks the children from the first one again on every tick, rather than going on from the one
            // running, so a condition at the front that stops holding stops the rest at once, such as "while
            // the player is in sight, chase them". The rest is aborted after the tick that says so.
            //
            // The children before the running one have finished, so each tick starts them again from the
            // beginning. Put only quick checks there, such as conditions, that finish in the tick they start. A
            // child that takes several ticks, such as a Wait, would start over on the tick after it finishes and
            // abort the child after it, which would then only get one tick each time the Wait finishes.
            bool reactive { };
        };

        Sequence(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_current { };
    };
}
