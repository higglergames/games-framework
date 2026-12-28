#pragma once

#include "blackboard.hpp"

namespace behaviour
{
    // TODO separate file
    enum class node_status
    {
        success, // It did what it does.
        failure, // It couldn't, or its condition doesn't hold.
        running  // It isn't done yet: tick it again next time.
    };

    // What every node gets when it is ticked.
    struct tick_context
    {
        // What the tree's nodes share.
        Blackboard& blackboard;

        // How long since the last tick.
        std::chrono::duration<float> elapsed { };

        // How long the tree has been ticked for in all, which timers count from. In double, since it grows for as
        // long as the game runs: a float would stop moving after a few days, and the timers with it.
        std::chrono::duration<double> time { };
    };

    // A node of a behaviour tree. Ticking it runs it a step: it starts when it is ticked while not running, and
    // finishes when a tick says Success or Failure. A running node can also be stopped from above, such as
    // when a reactive Selector switches to a more important branch, and is aborted then.
    //
    // Nodes made for a game derive from ActionNode or ConditionNode, or from DecoratorNode and CompositeNode for
    // new kinds of flow, and override the on_ functions.
    class Node
    {
    public:
        explicit Node(std::string name);

        virtual ~Node() = default;

        // Nodes own their children, and are owned by the tree: they can't be copied.
        Node(const Node&)            = delete;
        Node& operator=(const Node&) = delete;

        // Runs it a step: on_start first if it wasn't running, then on_tick, then on_finish if it is done. If on_tick
        // throws, the node counts as running until it is aborted, and if on_start does, as not started.
        node_status tick(const tick_context& context);

        // Stops it if it is running, calling on_abort, so it starts again from the beginning next time. A node may
        // stop its children this way, but not itself or a node above it from inside a tick, as they go on with
        // theirs afterwards and count as running again.
        void abort();

        [[nodiscard]] bool running() const;

        // What the last tick said, or nothing if it hasn't been ticked since it was made or aborted.
        [[nodiscard]] std::optional<node_status> last_status() const;

        // Shown when debugging, such as "Chase the player".
        [[nodiscard]] const std::string& name() const;

    protected:
        // Before the first tick of a run, such as to start a timer or pick a target.
        virtual void on_start(const tick_context& context);

        // A step of the run.
        virtual node_status on_tick(const tick_context& context) = 0;

        // After the tick that said Success or Failure.
        virtual void on_finish(const tick_context& context, node_status status);

        // When it is stopped while running, to undo what it started, such as stopping a sound of its own. A node with
        // children aborts the ones running.
        //
        // When a reactive Selector or Sequence stops it, the child that takes over has already had its first tick, so
        // it must only undo its own state: stopping a walk here, for example, would also stop one that child has
        // just started.
        virtual void on_abort();

    private:
        std::string m_name;

        bool                       m_running { };
        std::optional<node_status> m_last_status;
    };
}
