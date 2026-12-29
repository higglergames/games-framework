#pragma once

#include "node.hpp"

namespace behaviour
{
    // A node with one child, whose run it changes, such as turning its result around or repeating it.
    class DecoratorNode : public Node
    {
    public:
        using Node::Node;

        // Makes the child, replacing the one there was, which is aborted first if it is running. Not from inside a
        // tick of the tree, as the one there was may be in the middle of its own.
        template <typename T, typename... Arguments>
        T& set_child(Arguments&&... arguments)
        {
            if (m_child)
            {
                m_child->abort();
            }

            auto node  = std::make_unique<T>(std::forward<Arguments>(arguments)...);
            T&   child = *node;

            m_child = std::move(node);

            return child;
        }

        // Null until set_child.
        [[nodiscard]] Node*       child();
        [[nodiscard]] const Node* child() const;

    protected:
        // Ticks the child. Failure if there is none.
        node_status tick_child(const tick_context& context) const;

        // Aborts the child if it is running.
        void on_abort() override;

    private:
        std::unique_ptr<Node> m_child;
    };

    // Turns the child's Success into Failure and its Failure into Success, like "not".
    class Inverter : public DecoratorNode
    {
    public:
        using DecoratorNode::DecoratorNode;

    protected:
        node_status on_tick(const tick_context& context) override;
    };

    // Succeeds when the child finishes, whether it succeeded or failed, for something worth trying that mustn't
    // stop a Sequence.
    class ForceSuccess : public DecoratorNode
    {
    public:
        using DecoratorNode::DecoratorNode;

    protected:
        node_status on_tick(const tick_context& context) override;
    };

    // Fails when the child finishes, whether it succeeded or failed, such as to make a Selector go on to the next
    // child after this one.
    class ForceFailure : public DecoratorNode
    {
    public:
        using DecoratorNode::DecoratorNode;

    protected:
        node_status on_tick(const tick_context& context) override;
    };

    // Runs the child again each time it succeeds, a number of times or forever, and fails as soon as it fails.
    // Such as firing three shots. It runs the child once at most per tick, so a child that succeeds at once
    // can't keep a tick going forever.
    class Repeat : public DecoratorNode
    {
    public:
        struct settings
        {
            // How many times the child has to succeed. 0 repeats it forever, so the Repeat never succeeds.
            std::size_t count { };
        };

        Repeat(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_succeeded { };
    };

    // Runs the child again each time it fails, a number of times or forever, and succeeds as soon as it
    // succeeds. Such as trying to pick a lock. Like Repeat, it runs the child once at most per tick.
    class Retry : public DecoratorNode
    {
    public:
        struct settings
        {
            // The most times the child is tried, counting the first: the Retry fails when the child has failed
            // this many times. 1 tries it once with no retry, 3 retries it twice. 0 retries it forever.
            std::size_t attempts { };
        };

        Retry(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings    m_settings;
        std::size_t m_failed { };
    };

    // Fails, aborting the child, if the child is still running after a time, such as giving up a chase.
    class Timeout : public DecoratorNode
    {
    public:
        struct settings
        {
            std::chrono::duration<float> duration { 1.0f };
        };

        Timeout(std::string name, const settings& settings);

    protected:
        void       on_start(const tick_context& context) override;
        node_status on_tick(const tick_context& context) override;

    private:
        settings m_settings;

        std::chrono::duration<double> m_started { };
    };

    // After the child finishes, or is aborted while running, fails without running it for a time, such as a spell
    // that has to recharge. Aborting counts so that interrupting the child and starting it again doesn't skip the
    // wait.
    class Cooldown : public DecoratorNode
    {
    public:
        struct settings
        {
            std::chrono::duration<float> duration { 1.0f };
        };

        Cooldown(std::string name, const settings& settings);

    protected:
        node_status on_tick(const tick_context& context) override;
        void       on_abort() override;

    private:
        settings m_settings;

        // The tree's time when the child can run again.
        std::chrono::duration<double> m_ready { };

        // The tree's time at the last tick, which an abort counts the wait from, since it isn't told the time.
        std::chrono::duration<double> m_last_tick { };
    };
}
