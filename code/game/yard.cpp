#include "yard.hpp"

#include "opengl/framebuffer.hpp"
#include "opengl/shader_source.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"
#include "graphics/opengl/commands.hpp"
#include "math/directions.hpp"

namespace
{
    constexpr math::plane GROUND { .normal = math::directions::up, .distance = 0.0f };

    // The snowflakes' shape and surface.
    [[nodiscard]] Model make_snowflake()
    {
        const std::array<Model::made_part, 1> parts
        {
            {
                {
                    Geometry::sphere(6, 3).transformed(math::mat4::scaling({ 0.06f, 0.02f, 0.06f })),
                    { .diffuse = { 0.9f, 0.92f, 0.95f }, .specular = { 0.02f, 0.02f, 0.02f }, .shininess = 8.0f }
                }
            }
        };

        return Model { "Snowflake", parts };
    }

    // A fixed seed, so the snow falls the same way each run.
    constexpr std::uint32_t SNOW_SEED = 2025;

    // How long the snow has been falling when the scene first shows, so it is already lying.
    constexpr std::chrono::seconds SNOW_WARM_UP { 12 };
}

Yard::Yard(const OpenGLFunctions& opengl, const std::filesystem::path& shaders_directory, const std::filesystem::path& models_directory)
    : m_opengl(opengl)
    , m_house(models_directory / "house.obj")
    , m_wanderer_model(Wanderer::model())
    , m_scene(place(m_house, m_wanderer_model))
    , m_wanderer(m_scene.objects().back())
    , m_door(object_named(m_scene, "House_Door_Front"), object_named(m_scene, "House_DoorKnob_Front"))
    , m_snowflake(make_snowflake())
    , m_snow(m_snowflake, snow_settings(m_house, m_scene.bounds()), SNOW_SEED)
    , m_sun
    {
        .direction = { -0.4f, -1.0f, -0.6f },
        .color     = { 1.0f, 0.95f, 0.9f },
        .intensity = 1.0f,
        .ambient   = 0.35f
    }
    , m_shadow_map(opengl, { })
    , m_solid_pipeline({ .depth_test = true, .cull_back_faces = true, .srgb_framebuffer = true })
    , m_see_through_pipeline({ .depth_test = true, .depth_write = false, .cull_back_faces = true, .srgb_framebuffer = true, .alpha_blending = true })
{
    core::Logger::info("Loaded models from {}", core::utf8::to_string(models_directory));

    const math::aabb scene_bounds = m_scene.bounds();

    m_snow.set_position({ scene_bounds.centre().x, scene_bounds.maximum.y + 1.0f, scene_bounds.centre().z });
    m_snow.warm_up(SNOW_WARM_UP);

    m_lit_program.create();
    m_shadow_program.create();
    m_instanced_program.create();

    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::vertex>   vertex_shader;
    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::fragment> fragment_shader;

    vertex_shader.create();
    fragment_shader.create();

    // The destructor doesn't run when the constructor throws.
    try
    {
        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "blinn_phong.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { shaders_directory / "blinn_phong.frag" } }.text());
        m_lit_program.link(vertex_shader, fragment_shader);

        // Lit by the same fragment shader.
        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "blinn_phong_instanced.vert" } }.text());
        m_instanced_program.link(vertex_shader, fragment_shader);

        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "shadow_depth.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { shaders_directory / "shadow_depth.frag" } }.text());
        m_shadow_program.link(vertex_shader, fragment_shader);
    }
    catch (...)
    {
        fragment_shader.destroy();
        vertex_shader.destroy();
        destroy_programs();
        throw;
    }

    fragment_shader.destroy();
    vertex_shader.destroy();
}

Yard::~Yard()
{
    destroy_programs();
}

void Yard::destroy_programs()
{
    m_instanced_program.destroy();
    m_shadow_program.destroy();
    m_lit_program.destroy();
}

Scene& Yard::scene()
{
    return m_scene;
}

const Wanderer& Yard::wanderer() const
{
    return m_wanderer;
}

const Door& Yard::door() const
{
    return m_door;
}

bool Yard::use(const SceneObject& object)
{
    if (!m_door.has_knob(object))
    {
        return false;
    }

    m_door.use();

    return true;
}

void Yard::update(const std::chrono::duration<float> elapsed, const std::optional<math::ray>& mouse_ray, const bool wanderer_held, const bool door_held)
{
    std::optional<core::vec3> threat;

    if (mouse_ray)
    {
        if (const std::optional<float> distance = mouse_ray->intersect(GROUND))
        {
            threat = mouse_ray->point_at(*distance);
        }
    }

    m_wanderer.set_threat(threat);
    m_wanderer.update(elapsed, wanderer_held);

    m_door.update(elapsed, door_held);

    m_snow.update(elapsed);
}

void Yard::draw(Renderer& renderer, const Camera& camera, const int width, const int height)
{
    constexpr auto color_and_depth = static_cast<graphics::opengl::command_clear_buffer>(std::to_underlying(graphics::opengl::command_clear_buffer::color) | std::to_underlying(graphics::opengl::command_clear_buffer::depth));

    m_shadow_map.fit(m_sun, m_scene.bounds());

    // Applied before clearing, since the sRGB conversion also applies to the clear color.
    m_solid_pipeline.apply();

    renderer.set_camera(camera);
    renderer.set_light(m_sun, m_shadow_map);

    // First the scene's depth as the sun sees it. See-through surfaces cast no shadow, and neither does the snow,
    // whose flakes are too small for their shadows to show.
    m_shadow_map.begin();
    m_shadow_program.bind();
    renderer.draw_solid(m_scene);

    // Then the scene from the camera, into the window, lit where the shadow map shows nothing in the way.
    Framebuffer::bind_window(m_opengl, width, height);

    // A light sky blue, in linear color: (0.69, 0.77, 0.87) on screen once converted to sRGB.
    graphics::opengl::Commands::clear_color(0.434f, 0.554f, 0.729f, 1.0f);
    graphics::opengl::Commands::clear(color_and_depth);

    m_lit_program.bind();
    renderer.draw_solid(m_scene);

    m_instanced_program.bind();
    m_snow.draw_solid(renderer);

    m_see_through_pipeline.apply();
    m_lit_program.bind();
    renderer.draw_see_through(m_scene, camera);

    m_instanced_program.bind();
    m_snow.draw_see_through(renderer, camera);
}

Scene Yard::place(const Model& house, const Model& wanderer)
{
    Scene scene;

    scene.add(house);
    scene.add(wanderer);

    return scene;
}

SceneObject& Yard::object_named(Scene& scene, const std::string_view name)
{
    const auto found = std::ranges::find(scene.objects(), name, &SceneObject::name);

    if (found == scene.objects().end())
    {
        throw std::runtime_error(std::format("The house model has no {} object", name));
    }

    return *found;
}

ParticleSystem::settings Yard::snow_settings(const Model& house, const math::aabb& scene_bounds)
{
    const auto walls = std::ranges::find(house.objects(), std::string_view { "House_Walls" }, &Model::object::name);

    if (walls == house.objects().end())
    {
        throw std::runtime_error("The house model has no House_Walls object, which the snow lands on");
    }

    const math::aabb walls_bounds = walls->bounds;

    return
    {
        .flight =
        {
            .spread           = { scene_bounds.size().x, 0.0f, scene_bounds.size().z },
            .velocity_minimum = { -0.25f, -0.6f, -0.25f },
            .velocity_maximum = {  0.25f, -0.3f,  0.25f },
            .spin_minimum     = 1.0f,
            .spin_maximum     = 3.0f,
            .drag             = 1.5f,
            .rate             = 120.0f,
            .rest_time        = 2.5f,
            .fade_time        = 1.0f
        },
        .gravity = 1.5f,
        .floor   = [walls_bounds](const float x, const float z)
        {
            const bool over_house = x >= walls_bounds.minimum.x && x <= walls_bounds.maximum.x && z >= walls_bounds.minimum.z && z <= walls_bounds.maximum.z;

            return over_house ? walls_bounds.maximum.y : 0.0f;
        }
    };
}
