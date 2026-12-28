#pragma once

#include "blackboard.hpp"
#include "node.hpp"

namespace behaviour
{
    // A behaviour tree: a root node, with the nodes under it, and the blackboard they share. Tick it once a
    // frame, or less often for things far away. When the root finishes, the next tick starts it again.
    //
    //     behaviour::Tree tree { "Guard" };
    //
    //     auto& root   = tree.set_root<behaviour::Selector>("Root", behaviour::Selector::settings { .reactive = true });
    //     auto& attack = root.add<behaviour::Sequence>("Attack", behaviour::Sequence::settings { });
    //
    //     attack.add<behaviour::FunctionCondition>("Sees the player", [](const behaviour::tick_context& context) { ... });
    //     attack.add<ChasePlayer>("Chase");
    //
    //     root.add<Patrol>("Patrol");
    //
    //     tree.tick(frame_time);
    class Tree
    {
    public:
        explicit Tree(std::string name);

        // Makes the root node, replacing the one there was, which is aborted first if it is running. Not from inside
        // a tick, as it destroys the nodes being ticked.
        template <typename T, typename... Arguments>
        T& set_root(Arguments&&... arguments)
        {
            if (m_root)
            {
                m_root->abort();
            }

            auto node = std::make_unique<T>(std::forward<Arguments>(arguments)...);
            T&   root = *node;

            m_root = std::move(node);

            return root;
        }

        // Runs the root a step, elapsed after the last tick. An elapsed that is negative or not a number counts as
        // no time. Failure if there is no root.
        //
        // What a node throws comes out of here, such as when the blackboard has no value asked for, and leaves the
        // nodes that were being ticked running, part-way through their step. A game that catches it and goes on must
        // call abort() before the next tick, so they start from the beginning.
        node_status tick(std::chrono::duration<float> elapsed);

        // Stops whatever is running, so the next tick starts from the beginning. Not from inside a tick, as the nodes
        // being ticked go on with it afterwards. A node that wants this can leave a value on the blackboard for the
        // game to act on once tick() returns.
        void abort();

        [[nodiscard]] Blackboard&       blackboard();
        [[nodiscard]] const Blackboard& blackboard() const;

        // Null until set_root.
        [[nodiscard]] Node*       root();
        [[nodiscard]] const Node* root() const;

        [[nodiscard]] const std::string& name() const;

        // How long it has been ticked for in all.
        [[nodiscard]] std::chrono::duration<double> time() const;

    private:
        std::string m_name;

        Blackboard            m_blackboard;
        std::unique_ptr<Node> m_root;

        std::chrono::duration<double> m_time { };
    };
}
