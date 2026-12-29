#include "wanderer.hpp"

#include "math/colors.hpp"
#include "math/constants.hpp"
#include "math/directions.hpp"
#include "math/functions.hpp"

namespace
{
    using seconds = std::chrono::duration<float>;

    // In world units a second, and radians a second.
    constexpr float WALK_SPEED  = 1.3f;
    constexpr float RUN_SPEED   = 3.0f;
    constexpr float TURN_SPEED  = 6.0f;
    constexpr float FALL_SPEED  = 6.0f;

    constexpr float BODY_DIAMETER = 0.6f;

    // Half its width, and a little more, which it keeps from the house's walls.
    constexpr float CLEARANCE = BODY_DIAMETER / 2.0f + 0.02f;

    // It runs when the mouse comes this close, and stops when it is this far away.
    constexpr float CLOSE_DISTANCE = 1.8f;
    constexpr float SAFE_DISTANCE  = 3.2f;

    constexpr seconds WAIT_TIME          { 1.2f };
    constexpr seconds LOOK_AROUND_TIME   { 2.4f };
    constexpr seconds LOOK_AROUND_REST   { 10.0f };
    constexpr seconds RUNNING_LIMIT      { 3.0f };
    constexpr seconds REST_AFTER_RUNNING { 2.5f };

    // A long frame, such as the first one after loading, is ticked as this long, so it doesn't jump across the yard.
    constexpr seconds LONGEST_STEP { 0.1f };

    // How far it turns its head each way when looking around, in radians.
    constexpr float LOOK_AROUND_ANGLE = 0.9f;

    // The yard inside the fence, and the house's foundation, on the ground. From the house model.
    constexpr float YARD_HALF_WIDTH  = 5.1f;
    constexpr float YARD_HALF_DEPTH  = 4.6f;
    constexpr float HOUSE_HALF_WIDTH = 3.15f;
    constexpr float HOUSE_HALF_DEPTH = 2.65f;

    // How much further out than its clearance it turns the house's corners, so it goes round them without
    // brushing the walls.
    constexpr float CORNER_MARGIN = 0.1f;

    // The names of what the tree's nodes share on the blackboard.
    constexpr std::string_view SPOT_KEY   = "spot";
    constexpr std::string_view THREAT_KEY = "threat";

    // The direction heading faces on the ground, in radians around the y axis from +z.
    core::vec3 facing(const float heading)
    {
        return { math::sin(heading), 0.0f, math::cos(heading) };
    }

    // The same direction as an angle between -pi and pi, so turning takes the short way round.
    float wrapped(const float angle)
    {
        return std::remainder(angle, 2.0f * math::pi);
    }

    // The nearest place to point, on the ground, where it can stand: in the yard, and out of the house, which it
    // leaves the shortest way.
    core::vec3 nearest_standing_place(const core::vec3& point)
    {
        float x = std::clamp(point.x, -YARD_HALF_WIDTH, YARD_HALF_WIDTH);
        float z = std::clamp(point.z, -YARD_HALF_DEPTH, YARD_HALF_DEPTH);

        const float half_width = HOUSE_HALF_WIDTH + CLEARANCE;
        const float half_depth = HOUSE_HALF_DEPTH + CLEARANCE;

        if (std::abs(x) < half_width && std::abs(z) < half_depth)
        {
            if (half_width - std::abs(x) < half_depth - std::abs(z))
            {
                x = std::copysign(half_width, x);
            }
            else
            {
                z = std::copysign(half_depth, z);
            }
        }

        return { x, 0.0f, z };
    }

    // Whether walking straight between two points on the ground goes into the house, past the clearance it keeps.
    bool crosses_house(const core::vec3& from, const core::vec3& to)
    {
        // A little inside the clearance, so walking along a wall that walk() pushed it against doesn't count.
        const float half_width = HOUSE_HALF_WIDTH + CLEARANCE - 0.01f;
        const float half_depth = HOUSE_HALF_DEPTH + CLEARANCE - 0.01f;

        // The part of the way, from 0 to 1, that is inside the house along each axis, narrowed one axis after
        // the other. The way goes in if any of it is left.
        float enter = 0.0f;
        float leave = 1.0f;

        const auto inside_along = [&enter, &leave](const float start, const float change, const float half)
        {
            if (change == 0.0f)
            {
                return std::abs(start) < half;
            }

            const float first  = (-half - start) / change;
            const float second = (half - start) / change;

            enter = std::max(enter, std::min(first, second));
            leave = std::min(leave, std::max(first, second));

            return enter < leave;
        };

        return inside_along(from.x, to.x - from.x, half_width) && inside_along(from.z, to.z - from.z, half_depth);
    }

    // Where to walk next on the way from feet to destination, both on the ground: straight there, or when the
    // house is in the way, to the next corner of the shortest way round it. That way is found among straight
    // lines between feet, the house's corners and destination that miss the house. Asked again at every step, it
    // goes from corner to corner until the way is clear. Straight there when there is no way round either, such
    // as from inside the house, which walk() then pushes it out of.
    core::vec3 next_waypoint(const core::vec3& feet, const core::vec3& destination)
    {
        if (!crosses_house(feet, destination))
        {
            return destination;
        }

        const float corner_x = HOUSE_HALF_WIDTH + CLEARANCE + CORNER_MARGIN;
        const float corner_z = HOUSE_HALF_DEPTH + CLEARANCE + CORNER_MARGIN;

        // Feet first, then the corners, then destination.
        constexpr std::size_t POINTS      = 6;
        constexpr std::size_t DESTINATION = POINTS - 1;

        const std::array<core::vec3, POINTS> points
        {{
            feet,
            { -corner_x, 0.0f, -corner_z },
            {  corner_x, 0.0f, -corner_z },
            {  corner_x, 0.0f,  corner_z },
            { -corner_x, 0.0f,  corner_z },
            destination
        }};

        // The shortest way from feet to each point (Dijkstra's method), and the point before each on it.
        std::array<float, POINTS>       length;
        std::array<std::size_t, POINTS> previous;
        std::array<bool, POINTS>        done { };

        length.fill(std::numeric_limits<float>::infinity());
        previous.fill(POINTS);
        length[0] = 0.0f;

        for (std::size_t round = 0; round < POINTS; ++round)
        {
            std::size_t nearest = POINTS;

            for (std::size_t point = 0; point < POINTS; ++point)
            {
                if (!done[point] && std::isfinite(length[point]) && (nearest == POINTS || length[point] < length[nearest]))
                {
                    nearest = point;
                }
            }

            if (nearest == POINTS)
            {
                break;
            }

            done[nearest] = true;

            for (std::size_t point = 0; point < POINTS; ++point)
            {
                if (done[point] || crosses_house(points[nearest], points[point]))
                {
                    continue;
                }

                if (const float through = length[nearest] + (points[point] - points[nearest]).length(); through < length[point])
                {
                    length[point]   = through;
                    previous[point] = nearest;
                }
            }
        }

        if (previous[DESTINATION] == POINTS)
        {
            return destination;
        }

        // Back from destination to the first point of the way that isn't where it stands, such as the corner it
        // has just reached.
        std::size_t next = DESTINATION;

        for (std::size_t point = DESTINATION; point != 0; point = previous[point])
        {
            if ((points[point] - feet).length() > 0.001f)
            {
                next = point;
            }
        }

        return points[next];
    }

    // A place it walks to, on the ground.
    struct spot
    {
        std::string_view name { };
        float            x    { };
        float            z    { };
    };

    // Around the front and both sides of the house, through the gaps the trees in the yard's corners leave, and
    // back again.
    constexpr std::array<spot, 8> SPOTS
    {{
        { "the front door",         0.0f,   4.0f  },
        { "the front right corner", 4.4f,   3.7f  },
        { "the right side",         4.4f,  -1.8f  },
        { "the front right corner", 4.4f,   3.7f  },
        { "the front door",         0.0f,   4.0f  },
        { "the tree by the house", -3.45f,  3.05f },
        { "the left side",         -4.4f,  -1.8f  },
        { "the tree by the house", -3.45f,  3.05f }
    }};
}

// Walks to the spot the blackboard names, round the house if it is in the way, and succeeds once there.
class Wanderer::WalkToSpot : public behaviour::ActionNode
{
public:
    WalkToSpot(std::string name, Wanderer& wanderer)
        : ActionNode(std::move(name))
        , m_wanderer(wanderer)
    {
    }

    // The spot it is walking to, for the status text.
    [[nodiscard]] static std::string_view target(const behaviour::Blackboard& blackboard)
    {
        return SPOTS[blackboard.get_or<std::size_t>(SPOT_KEY, 0) % SPOTS.size()].name;
    }

protected:
    behaviour::node_status on_tick(const behaviour::tick_context& context) override
    {
        const spot&      destination = SPOTS[context.blackboard.get_or<std::size_t>(SPOT_KEY, 0) % SPOTS.size()];
        const core::vec3 feet        = m_wanderer.feet();
        const core::vec3 ground { feet.x, 0.0f, feet.z };
        const core::vec3 target { destination.x, 0.0f, destination.z };

        const core::vec3 waypoint    = next_waypoint(ground, target);
        const core::vec3 to_waypoint = waypoint - ground;

        const float distance = to_waypoint.length();
        const float step     = WALK_SPEED * context.elapsed.count();

        if (distance <= step)
        {
            m_wanderer.walk(to_waypoint, context.elapsed.count());

            // At a corner of the house, it walks on from there at the next tick.
            return waypoint.x == target.x && waypoint.z == target.z ? behaviour::node_status::success : behaviour::node_status::running;
        }

        m_wanderer.walk(to_waypoint * (step / distance), context.elapsed.count());
        return behaviour::node_status::running;
    }

private:
    Wanderer& m_wanderer;
};

// Runs straight away from the mouse, and succeeds once it is far enough away or the mouse has gone.
class Wanderer::RunAway : public behaviour::ActionNode
{
public:
    RunAway(std::string name, Wanderer& wanderer)
        : ActionNode(std::move(name))
        , m_wanderer(wanderer)
    {
    }

protected:
    behaviour::node_status on_tick(const behaviour::tick_context& context) override
    {
        const core::vec3* const threat = context.blackboard.find<core::vec3>(THREAT_KEY);

        if (threat == nullptr)
        {
            return behaviour::node_status::success;
        }

        const core::vec3 feet = m_wanderer.feet();
        const core::vec3 away { feet.x - threat->x, 0.0f, feet.z - threat->z };

        const float distance = away.length();

        if (distance >= SAFE_DISTANCE)
        {
            return behaviour::node_status::success;
        }

        // Right under the mouse there is no away, so it runs the way it faces.
        const core::vec3 direction = distance > 0.001f ? away / distance : facing(m_wanderer.m_heading);

        m_wanderer.walk(direction * (RUN_SPEED * context.elapsed.count()), context.elapsed.count());
        return behaviour::node_status::running;
    }

private:
    Wanderer& m_wanderer;
};

// Turns one way, then the other, then back to where it faced. If something more important stops it half way, that
// goes on from the way it faces by then.
class Wanderer::LookAround : public behaviour::ActionNode
{
public:
    LookAround(std::string name, Wanderer& wanderer)
        : ActionNode(std::move(name))
        , m_wanderer(wanderer)
    {
    }

protected:
    void on_start(const behaviour::tick_context& context) override
    {
        m_started       = context.time;
        m_start_heading = m_wanderer.m_heading;
    }

    behaviour::node_status on_tick(const behaviour::tick_context& context) override
    {
        const float progress = std::min(static_cast<float>((context.time - m_started) / LOOK_AROUND_TIME), 1.0f);

        m_wanderer.m_heading = m_start_heading + LOOK_AROUND_ANGLE * math::sin(2.0f * math::pi * progress);
        m_wanderer.place(m_wanderer.feet());

        return progress >= 1.0f ? behaviour::node_status::success : behaviour::node_status::running;
    }

private:
    Wanderer& m_wanderer;

    std::chrono::duration<double> m_started { };
    float                         m_start_heading { };
};

Model Wanderer::model()
{
    // A warm orange, and nearly black, in linear color.
    const material body_surface { .diffuse = { 0.9f, 0.3f, 0.05f }, .specular = { 0.4f, 0.4f, 0.4f }, .shininess = 24.0f };
    const material eye_surface  { .diffuse = { 0.02f, 0.02f, 0.02f }, .specular = math::colors::white, .shininess = 64.0f };

    const auto sphere = Geometry::sphere(32, 16);
    const auto eye    = Geometry::sphere(16, 8);

    constexpr auto radius = BODY_DIAMETER / 2.0f;

    // The eyes sit on the front of the body, towards +z, a little apart and above its middle.
    const std::array<Model::made_part, 3> parts
    {{
        { sphere.transformed(math::mat4::translation({ 0.0f, radius, 0.0f }) * math::mat4::scaling({ BODY_DIAMETER, BODY_DIAMETER, BODY_DIAMETER })), body_surface },
        { eye.transformed(math::mat4::translation({ -0.11f, radius + 0.1f, 0.25f }) * math::mat4::scaling({ 0.11f, 0.11f, 0.11f })), eye_surface },
        { eye.transformed(math::mat4::translation({  0.11f, radius + 0.1f, 0.25f }) * math::mat4::scaling({ 0.11f, 0.11f, 0.11f })), eye_surface }
    }};

    return { "Wanderer", parts };
}

Wanderer::Wanderer(SceneObject& object)
    : m_object(object)
    , m_centre_height(object.bounds().centre().y)
    , m_tree("Wanderer")
{
    m_tree.blackboard().set<std::size_t>(SPOT_KEY, 0);

    // Facing away from the house, at the front door.
    place({ SPOTS[0].x, 0.0f, SPOTS[0].z });

    // Reactive, so the mouse coming close stops the patrol at once.
    auto& root = m_tree.set_root<behaviour::Selector>("Wanderer", behaviour::Selector::settings { .reactive = true });

    auto& flee = root.add<behaviour::Sequence>("Run from the mouse", behaviour::Sequence::settings { });

    const auto mouse_is_close = [this](const behaviour::tick_context& context) { return threatened(context.blackboard); };

    flee.add<behaviour::FunctionCondition>("The mouse is close", mouse_is_close);

    flee.add<behaviour::Cooldown>("Rest after running", behaviour::Cooldown::settings { .duration = REST_AFTER_RUNNING })
        .set_child<behaviour::Timeout>("Give up running", behaviour::Timeout::settings { .duration = RUNNING_LIMIT })
        .set_child<RunAway>("Run away", *this);

    // While it rests, so the patrol doesn't walk it back under the mouse. Reactive, so it stops as soon as the
    // mouse moves away; the condition before the running child is a quick one, as a reactive Sequence needs.
    auto& tired = root.add<behaviour::Sequence>("Too tired to run", behaviour::Sequence::settings { .reactive = true });

    tired.add<behaviour::FunctionCondition>("The mouse is close", mouse_is_close);
    tired.add<behaviour::FunctionAction>("Catch its breath", [](const behaviour::tick_context&) { return behaviour::node_status::running; });

    auto& patrol = root.add<behaviour::Sequence>("Patrol", behaviour::Sequence::settings { });

    patrol.add<WalkToSpot>("Walk to", *this);
    patrol.add<behaviour::Wait>("Wait", behaviour::Wait::settings { .duration = WAIT_TIME });

    // The Cooldown fails while it rests, which mustn't stop the patrol.
    patrol.add<behaviour::ForceSuccess>("Sometimes")
        .set_child<behaviour::Cooldown>("Not too often", behaviour::Cooldown::settings { .duration = LOOK_AROUND_REST })
        .set_child<LookAround>("Look around", *this);

    patrol.add<behaviour::FunctionAction>("Pick the next spot", [](const behaviour::tick_context& context)
    {
        std::size_t& index = context.blackboard.get<std::size_t>(SPOT_KEY);

        index = (index + 1) % SPOTS.size();

        return behaviour::node_status::success;
    });
}

const SceneObject& Wanderer::object() const
{
    return m_object;
}

void Wanderer::set_threat(const std::optional<core::vec3>& point)
{
    if (point)
    {
        m_tree.blackboard().set<core::vec3>(THREAT_KEY, *point);
    }
    else
    {
        m_tree.blackboard().erase(THREAT_KEY);
    }
}

void Wanderer::update(const std::chrono::duration<float> elapsed, const bool held)
{
    const bool let_go = m_held && !held;

    m_held = held;

    if (held)
    {
        // The gizmo may have turned it, so it carries on facing that way.
        const auto forward = m_object.rotation().transform_direction(math::directions::front);

        m_heading = std::atan2(forward.x, forward.z);

        m_tree.abort();
        return;
    }

    // Upright again, if the gizmo tipped it over, as not everything the tree does places it, such as resting.
    if (let_go)
    {
        place(feet());
    }

    const seconds step = std::min(elapsed, LONGEST_STEP);

    // Back down to the ground, if the gizmo lifted it.
    if (const core::vec3 feet = this->feet(); feet.y != 0.0f)
    {
        place({ feet.x, std::max(feet.y - FALL_SPEED * step.count(), 0.0f), feet.z });
    }

    // Back into the yard or out of the house at walking speed, if the gizmo left it where it can't stand. The
    // tree waits until then, as its first step would jump it there.
    const core::vec3 feet = this->feet();
    const core::vec3 to_standing = nearest_standing_place(feet) - core::vec3 { feet.x, 0.0f, feet.z };

    m_walking_back = to_standing.length() > 0.0f;

    if (m_walking_back)
    {
        const float distance = to_standing.length();

        turn_towards(std::atan2(to_standing.x, to_standing.z), step.count());
        place(feet + to_standing * (std::min(WALK_SPEED * step.count(), distance) / distance));

        return;
    }

    m_tree.tick(step);
}

std::string Wanderer::activity() const
{
    if (m_held)
    {
        return "Held by the gizmo";
    }

    if (m_walking_back)
    {
        return "Walking back to where it can stand";
    }

    std::string activity;

    // Down the tree along the running nodes. Decorators only change how their child runs, so they are left out.
    for (const behaviour::Node* node = m_tree.root(); node != nullptr && node->running(); )
    {
        const behaviour::Node* next = nullptr;

        if (const auto* composite = dynamic_cast<const behaviour::CompositeNode*>(node))
        {
            if (node != m_tree.root())
            {
                activity += std::format("{}{}", activity.empty() ? "" : " » ", node->name());
            }

            for (const std::unique_ptr<behaviour::Node>& child : composite->children())
            {
                if (child->running())
                {
                    next = child.get();
                }
            }
        }
        else if (const auto* decorator = dynamic_cast<const behaviour::DecoratorNode*>(node))
        {
            next = decorator->child();
        }
        else
        {
            activity += std::format("{}{}", activity.empty() ? "" : " » ", node->name());

            if (dynamic_cast<const WalkToSpot*>(node) != nullptr)
            {
                activity += std::format(" {}", WalkToSpot::target(m_tree.blackboard()));
            }
        }

        node = next;
    }

    // Between one run of the tree finishing and the next starting, nothing is running.
    if (!activity.empty())
    {
        m_last_activity = std::move(activity);
    }

    return m_last_activity;
}

void Wanderer::turn_towards(const float heading, const float elapsed)
{
    const float difference = wrapped(heading - m_heading);
    const float most       = TURN_SPEED * elapsed;

    m_heading = wrapped(m_heading + std::clamp(difference, -most, most));
}

void Wanderer::walk(const core::vec3& offset, const float elapsed)
{
    if (offset.x != 0.0f || offset.z != 0.0f)
    {
        turn_towards(std::atan2(offset.x, offset.z), elapsed);
    }

    const core::vec3 feet = this->feet();

    // Kept in the yard, and out of the house the shortest way, if the step went into it.
    const core::vec3 standing = nearest_standing_place(feet + offset);

    place({ standing.x, feet.y, standing.z });
}

bool Wanderer::threatened(const behaviour::Blackboard& blackboard) const
{
    const core::vec3* const threat = blackboard.find<core::vec3>(THREAT_KEY);

    if (threat == nullptr)
    {
        return false;
    }

    const core::vec3 feet = this->feet();

    return core::vec3 { feet.x - threat->x, 0.0f, feet.z - threat->z }.length() < CLOSE_DISTANCE;
}

core::vec3 Wanderer::feet() const
{
    const core::vec3& position = m_object.position();

    return { position.x, position.y - m_centre_height, position.z };
}

void Wanderer::place(const core::vec3& point)
{
    m_object.set_position({ point.x, point.y + m_centre_height, point.z });
    m_object.set_rotation(math::mat4::rotation_y(m_heading));
}
