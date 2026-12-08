#pragma once

#include "composite_node.hpp"

namespace behaviour
{
    // Runs its children one after the other while they succeed, like "and": it succeeds when they all have, and
    // fails as soon as one fails. Such as walking to the door, opening it, then going through.
    class Sequence : public CompositeNode
    {
    public:
        struct settings
        {
            // Checks the children from the first one again on every tick, rather than going on from the one
            // running, so a condition at the front that stops holding stops the rest at once, such as "while
            // the player is in sight, chase them".
            bool reactive { };
        };

        explicit Sequence(std::string name, const settings& settings = { });

    protected:
        void       on_start(const tick_context& context) override;
        NodeStatus on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_current { };
    };
}
