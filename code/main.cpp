#include "audio.hpp"
#include "button.hpp"
#include "camera.hpp"
#include "camera_timeline.hpp"
#include "checkbox.hpp"
#include "font_atlas.hpp"
#include "framebuffer.hpp"
#include "gizmo.hpp"
#include "label.hpp"
#include "layout_group.hpp"
#include "model.hpp"
#include "opengl_debug_output.hpp"
#include "opengl_functions.hpp"
#include "orbit_camera_controller.hpp"
#include "particle_system.hpp"
#include "pipeline_state.hpp"
#include "renderer.hpp"
#include "scene.hpp"
#include "settings_file.hpp"
#include "shader_bindings.hpp"
#include "shader_program.hpp"
#include "shadow_map.hpp"
#include "splash_screen.hpp"
#include "sprite_atlas.hpp"
#include "sprite_particle_system.hpp"
#include "sprite_renderer.hpp"
#include "text_field.hpp"
#include "text_layout.hpp"
#include "text_renderer.hpp"
#include "core/constants.hpp"
#include "game/options_menu.hpp"
#include "game/wanderer.hpp"
#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/functions.hpp"
#include "platforms/window_manager.hpp"

namespace
{
    // The folder of the running executable. The build copies the shaders next to it.
    std::filesystem::path executable_directory()
    {
        std::wstring path(MAX_PATH, L'\0');

        while (true)
        {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

            if (length < path.size())
            {
                path.resize(length);
                return std::filesystem::path { path }.parent_path();
            }

            path.resize(path.size() * 2);
        }
    }

    // A build without a console, opened from Explorer, has no standard output or error, and std::println to them
    // then throws. Those go to NUL instead, so their messages are simply lost.
    void discard_output_without_console()
    {
        for (FILE* stream : { stdout, stderr })
        {
            // INFO _fileno is -2 for a stream with nothing behind it.
            if (_fileno(stream) < 0)
            {
                FILE* reopened = nullptr;
                freopen_s(&reopened, "NUL", "w", stream);
            }
        }
    }

    // Shows an error that stops the game in a message box, since the builds without a console would otherwise
    // close without a word. The message is UTF-8, as file paths in it can be.
    void show_fatal_error(const std::string_view message)
    {
        const int length = MultiByteToWideChar(CP_UTF8, 0, message.data(), static_cast<int>(message.size()), nullptr, 0);

        std::wstring text(static_cast<std::size_t>(length), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, message.data(), static_cast<int>(message.size()), text.data(), length);

        MessageBoxW(nullptr, text.c_str(), L"Games Framework", MB_OK | MB_ICONERROR);
    }

    // The centre of the pixel under the mouse, from -1 to 1 across the window with y going up, as
    // Camera::ray_through takes it.
    std::pair<float, float> mouse_screen_point(const platform::WindowInput& input, const platform::WindowEvents& events)
    {
        const float x = (static_cast<float>(input.mouse_x()) + 0.5f) / static_cast<float>(events.width());
        const float y = (static_cast<float>(input.mouse_y()) + 0.5f) / static_cast<float>(events.height());

        return { x * 2.0f - 1.0f, 1.0f - y * 2.0f };
    }
}

int main(const int argc, char* argv[])
{
    discard_output_without_console();

    try
    {
        // --showcase flies the camera along cinematics/showcase.txt, with only the scene on the screen, as a demo
        // reel of the framework.
        const std::vector<std::string_view> arguments(argv + 1, argv + argc);

        const bool showcase_mode = std::ranges::contains(arguments, std::string_view { "--showcase" });

        // Where the app runs from, which the build copies its data next to.
        const std::filesystem::path app_directory = executable_directory();

        // The player's settings, such as the volumes and fullscreen, kept next to the app between runs.
        SettingsFile user_settings { app_directory / "settings.txt" };

        platform::WindowManager window_manager
        {
            {
                .title   = showcase_mode ? L"Games Framework - Showcase" : L"Games Framework",
                .width   = 1920,
                .height  = 1080,
                .samples = 4
            }
        };

        const OpenGLFunctions opengl;

        graphics::opengl::Functions::load();

        std::println("OpenGL {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_VERSION)));
        std::println("Renderer {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_RENDERER)));

        // In Debug builds, OpenGL mistakes are printed as they happen, and break into an attached debugger.
        const OpenGLDebugOutput opengl_debug_output { opengl };

        auto samples = 0;
        opengl.get_integer_v(graphics::opengl::GL_SAMPLES, &samples);
        std::println("Samples {}", samples);

        const std::filesystem::path shaders_directory = app_directory / "shaders";

        // The splash screen goes up first, with only its own shaders and logo, so there is something to see while
        // everything else loads.
        const ShaderProgram splash_program { opengl, shaders_directory / "splash.vert", shaders_directory / "splash.frag" };

        // Sprites, text and the splash screen go over everything, with their partly covered edge pixels blended
        // into what is behind.
        const PipelineState overlay_pipeline { { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true, .alpha_blending = true } };

        SplashScreen splash { opengl, app_directory / "splash" / "logo.png", { } };

        // The clock is read once a frame, and everything that moves is moved on by the time since the last frame,
        // from the splash screen on. The time spent loading lands in the first frame after it, which the splash
        // screen counts towards its minimum time while it still hides the scene.
        auto last_frame = std::chrono::steady_clock::now();

        const auto next_frame_time = [&last_frame](const std::chrono::steady_clock::time_point now)
        {
            const std::chrono::duration<float> elapsed = now - last_frame;

            last_frame = now;

            return elapsed;
        };

        splash.set_viewport_size(window_manager.events().width(), window_manager.events().height());

        // Into the window at its size now, since while the splash is alone on the screen nothing else sets the
        // viewport, which would stay at the size the window had when the context was made, such as before a
        // fullscreen start.
        const auto draw_splash = [&opengl, &window_manager, &overlay_pipeline, &splash_program, &splash]
        {
            Framebuffer::bind_window(opengl, window_manager.events().width(), window_manager.events().height());

            overlay_pipeline.apply();
            splash_program.use();
            splash.draw();
        };

        // Fullscreen before it shows, so it doesn't show as a window first.
        window_manager.window().set_fullscreen(user_settings.get_bool("window.fullscreen", false));
        window_manager.window().show();

        // Nothing can be drawn while loading, so the logo fades in first, and stays on the screen while the rest
        // loads.
        while (splash.phase() == SplashPhase::FadingIn)
        {
            if (!window_manager.events().process())
            {
                return 0;
            }

            splash.set_viewport_size(window_manager.events().width(), window_manager.events().height());
            splash.update(window_manager.input(), next_frame_time(std::chrono::steady_clock::now()));

            draw_splash();

            window_manager.context().swap_buffers();
        }

        const ShaderProgram shader_program { opengl, shaders_directory / "blinn_phong.vert", shaders_directory / "blinn_phong.frag" };
        const ShaderProgram unlit_program { opengl, shaders_directory / "unlit.vert", shaders_directory / "unlit.frag" };
        const ShaderProgram shadow_program { opengl, shaders_directory / "shadow_depth.vert", shaders_directory / "shadow_depth.frag" };
        const ShaderProgram text_program { opengl, shaders_directory / "text.vert", shaders_directory / "text.frag" };
        const ShaderProgram sprite_program { opengl, shaders_directory / "sprite.vert", shaders_directory / "sprite.frag" };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const std::filesystem::path models_directory = app_directory / "models";

        const Model house { models_directory / "house.obj" };

        std::println("Loaded models from {}", models_directory.string());

        // The font text will be drawn with, which fonts/default.ttf in the repository holds. The app still runs
        // without one, so a fresh checkout works before a font is added.
        const std::filesystem::path font_path = app_directory / "fonts" / "default.ttf";

        // The text's size, in interface pixels.
        constexpr float FONT_SIZE = 20.0f;

        std::optional<FontAtlas> font_atlas;

        // Makes the atlas for the display scale, filled at the text's size on the screen, and kept beside the app
        // so later starts don't read the font again, one file for each size. It is made again in the same place
        // when the scale changes, so the controls' and text layouts' pointers to it stay good, and they lay their
        // text out again from it.
        const auto make_font_atlas = [&opengl, &font_path, &app_directory, &font_atlas](const float display_scale)
        {
            const FontAtlas::settings font_settings { .pixel_size = FONT_SIZE, .display_scale = display_scale };

            const auto cache_path = app_directory / "cache" / std::format("{}_{}px.png", font_path.stem().string(), font_settings.pixel_size * display_scale);

            font_atlas.emplace(opengl, BinaryFile { font_path }, font_settings, cache_path);

            if (font_atlas->loaded_from_cache())
            {
                std::println("Loaded the atlas of font {} from {}", font_path.string(), cache_path.string());
            }
            else
            {
                std::println("Made the atlas of font {} at a display scale of {:g}", font_path.string(), display_scale);
            }
        };

        // The window's size in interface pixels, which the interface is placed in.
        const auto interface_size = [&window_manager]
        {
            const float scale = window_manager.input().display_scale();

            return core::vec2 { static_cast<float>(window_manager.events().width()) / scale, static_cast<float>(window_manager.events().height()) / scale };
        };

        if (exists(font_path))
        {
            make_font_atlas(window_manager.input().display_scale());
        }
        else
        {
            std::println("No font at {}, so there will be no text", font_path.string());
        }

        // The images in the sprites folder, packed into one texture, kept beside the app so later starts don't
        // pack them again.
        const std::filesystem::path sprites_directory = app_directory / "sprites";
        const std::filesystem::path sprite_cache_path  = app_directory / "cache" / "sprites.png";

        const SpriteAtlas sprite_atlas { opengl, sprites_directory, sprite_cache_path, { } };

        if (sprite_atlas.loaded_from_cache())
        {
            std::println("Loaded the atlas of {} sprites from {}", sprite_atlas.sprites().size(), sprite_cache_path.string());
        }
        else
        {
            std::println("Packed {} sprites from {} into a {} x {} atlas", sprite_atlas.sprites().size(), sprites_directory.string(), sprite_atlas.width(), sprite_atlas.height());
        }

        // The sprites the demo in the bottom corners draws.
        const auto& panel_sprite = sprite_atlas.find("ui/panel");
        const auto& heart_sprite = sprite_atlas.find("icons/heart");
        const auto& coin_sprite  = sprite_atlas.find("icons/coin");
        const auto& gem_sprite   = sprite_atlas.find("icons/gem");
        const auto& star_sprite  = sprite_atlas.find("icons/star");

        // Small stars, coins and gems thrown up and to the left from the demo's star, which fall back turning, land
        // on the bottom of the window, and fade out.
        SpriteParticleSystem sparkles
        {
            sprite_atlas,
            { &star_sprite, &coin_sprite, &gem_sprite },
            {
                .velocity_minimum = { -140.0f, -380.0f },
                .velocity_maximum = {   10.0f, -260.0f },
                .spin_minimum     = -4.0f,
                .spin_maximum     =  4.0f,
                .scale_minimum    = 0.25f,
                .scale_maximum    = 0.45f,
                .gravity          = 700.0f,
                .drag             = 0.5f,
                .rate             = 6.0f,
                .lifetime         = 4.0f,
                .rest_time        = 1.0f,
                .fade_time        = 0.6f,
                .floor            = [&interface_size](float)
                {
                    return interface_size().y;
                }
            },
            // A fixed seed, like the snow's.
            7
        };

        // The demo's star: how fast it turns, and which way.
        constexpr float SLOWEST_STAR_SPEED = 1.0f / 16.0f;
        constexpr float FASTEST_STAR_SPEED = 4.0f;

        float star_angle     = 0.0f;
        float star_speed     = 0.25f;
        float star_direction = 1.0f;
        bool  star_spinning  = true;

        const auto star_speed_text = [&star_speed] { return std::format("{:g} turns per second", star_speed); };

        // A panel in the top right corner that controls the star: a column with a title, a row with a text field
        // and a button that rename it, a row of buttons that stop and turn it around, its speed, and a row of
        // buttons that change the speed, and checkboxes that show and hide the icons and the status text.
        const Button::style button_style
        {
            .atlas   = &sprite_atlas,
            .normal  = &sprite_atlas.find("ui/button"),
            .hovered = &sprite_atlas.find("ui/button_hovered"),
            .pressed = &sprite_atlas.find("ui/button_pressed"),
            .border  = 10.0f,
            .font    = font_atlas ? &*font_atlas : nullptr
        };

        // Buttons in a row are at least this size, so short labels give buttons of the same size.
        const core::vec2 row_button_size { 100.0f, 36.0f };

        LayoutGroup star_panel
        {
            {
                .direction  = LayoutDirection::Vertical,
                .alignment  = LayoutAlignment::Centre,
                .spacing    = 10.0f,
                .padding    = { 16.0f, 14.0f },
                .atlas      = &sprite_atlas,
                .background = &panel_sprite,
                .border     = 10.0f
            }
        };

        const LayoutGroup::settings button_row { .direction = LayoutDirection::Horizontal, .spacing = 8.0f };

        constexpr std::string_view DEFAULT_STAR_NAME = "The star";

        Label*     star_title_label { };
        Label*     star_speed_label { };
        TextField* star_name_field  { };
        Button*    rename_button    { };

        if (font_atlas)
        {
            star_title_label = &star_panel.add<Label>(Label::settings { .text = std::string { DEFAULT_STAR_NAME } }, Label::style { .font = &*font_atlas, .color = { 1.0f, 0.85f, 0.3f } });

            const TextField::style text_field_style
            {
                .atlas   = &sprite_atlas,
                .normal  = &sprite_atlas.find("ui/text_field"),
                .focused = &sprite_atlas.find("ui/text_field_focused"),
                .caret   = &sprite_atlas.find("ui/pixel"),
                .font    = &*font_atlas
            };

            LayoutGroup& name_row = star_panel.add<LayoutGroup>(LayoutGroup::settings { .direction = LayoutDirection::Horizontal, .spacing = 8.0f });

            star_name_field = &name_row.add<TextField>(TextField::settings { .placeholder = "Name the star", .maximum_length = 32, .minimum_size = { 150.0f, 36.0f } }, text_field_style);
            rename_button   = &name_row.add<Button>(Button::settings { .label = "Rename", .minimum_size = { 90.0f, 36.0f } }, button_style);
        }

        LayoutGroup& spin_row       = star_panel.add<LayoutGroup>(button_row);
        Button&      spin_button    = spin_row.add<Button>(Button::settings { .label = "Stop", .minimum_size = row_button_size }, button_style);
        Button&      reverse_button = spin_row.add<Button>(Button::settings { .label = "Reverse", .minimum_size = row_button_size }, button_style);

        if (font_atlas)
        {
            star_speed_label = &star_panel.add<Label>(Label::settings { .text = star_speed_text() }, Label::style { .font = &*font_atlas });
        }

        LayoutGroup& speed_row     = star_panel.add<LayoutGroup>(button_row);
        Button&      slower_button = speed_row.add<Button>(Button::settings { .label = "Slower", .minimum_size = row_button_size }, button_style);
        Button&      faster_button = speed_row.add<Button>(Button::settings { .label = "Faster", .minimum_size = row_button_size }, button_style);

        const Checkbox::style checkbox_style
        {
            .atlas             = &sprite_atlas,
            .unchecked         = &sprite_atlas.find("ui/checkbox"),
            .unchecked_hovered = &sprite_atlas.find("ui/checkbox_hovered"),
            .checked           = &sprite_atlas.find("ui/checkbox_checked"),
            .checked_hovered   = &sprite_atlas.find("ui/checkbox_checked_hovered"),
            .font              = font_atlas ? &*font_atlas : nullptr
        };

        // Lined up on the left, in their own column.
        LayoutGroup& options_column = star_panel.add<LayoutGroup>(LayoutGroup::settings { .direction = LayoutDirection::Vertical, .alignment = LayoutAlignment::Start, .spacing = 6.0f });
        Checkbox&    show_icons     = options_column.add<Checkbox>(Checkbox::settings { .label = "Show the icons", .checked = true }, checkbox_style);
        Checkbox&    show_status    = options_column.add<Checkbox>(Checkbox::settings { .label = "Show the status", .checked = true }, checkbox_style);

        // Sound: a click for the buttons, a toggle for the checkboxes and music behind it all, from the sounds
        // folder. The app still runs without them, or without an audio output.
        const auto saved_volume = [&user_settings](const std::string_view name)
        {
            return std::clamp(user_settings.get_float(name, 1.0f), 0.0f, 1.0f);
        };

        Audio audio
        {
            {
                .volumes =
                {
                    .overall = saved_volume("volume.master"),
                    .sounds  = saved_volume("volume.effects"),
                    .music   = saved_volume("volume.music")
                }
            }
        };

        const auto save_settings = [&user_settings, &audio, &window_manager]
        {
            user_settings.set_float("volume.master", audio.volume());
            user_settings.set_float("volume.effects", audio.sound_volume());
            user_settings.set_float("volume.music", audio.music_volume());
            user_settings.set_bool("window.fullscreen", window_manager.window().fullscreen());

            if (user_settings.save())
            {
                std::println("Saved the settings to {}", user_settings.path().string());
            }
        };

        const std::filesystem::path sounds_directory = app_directory / "sounds";

        const auto load_sound = [&sounds_directory](const std::string_view name) -> std::optional<Sound>
        {
            try
            {
                return Sound { sounds_directory / name };
            }
            catch (const std::exception& exception)
            {
                std::println(stderr, "No sound {}: {}", name, exception.what());
                return std::nullopt;
            }
        };

        const std::optional<Sound> click_sound  = load_sound("click.wav");
        const std::optional<Sound> toggle_sound = load_sound("toggle.wav");

        std::optional<Music> music;

        try
        {
            music.emplace(sounds_directory / "music.ogg");
        }
        catch (const std::exception& exception)
        {
            std::println(stderr, "No music: {}", exception.what());
        }

        if (click_sound)
        {
            for (Button* button : { rename_button, &spin_button, &reverse_button, &slower_button, &faster_button })
            {
                if (button != nullptr)
                {
                    button->on_click([&audio, &click_sound] { audio.play(*click_sound, { }); });
                }
            }
        }

        if (toggle_sound)
        {
            for (Checkbox* checkbox : { &show_icons, &show_status })
            {
                checkbox->on_click([&audio, &toggle_sound] { audio.play(*toggle_sound, { }); });
            }
        }

        // The options menu, which Escape opens and closes over the scene, with the volumes.
        OptionsMenu options_menu
        {
            audio,
            {
                .atlas  = &sprite_atlas,
                .panel  = &panel_sprite,
                .shade  = &sprite_atlas.find("ui/shade"),
                .button = button_style,
                .slider =
                {
                    .atlas          = &sprite_atlas,
                    .track          = &sprite_atlas.find("ui/slider_track"),
                    .fill           = &sprite_atlas.find("ui/slider_fill"),
                    .handle         = &sprite_atlas.find("ui/slider_handle"),
                    .handle_hovered = &sprite_atlas.find("ui/slider_handle_hovered")
                },
                .checkbox = checkbox_style,
                .font     = font_atlas ? &*font_atlas : nullptr
            },
            {
                .click_sound  = click_sound ? &*click_sound : nullptr,
                .toggle_sound = toggle_sound ? &*toggle_sound : nullptr,
                .fullscreen   = window_manager.window().fullscreen()
            }
        };

        // Switches the window, keeps the menu's checkbox showing it, and saves it straight away.
        const auto set_fullscreen = [&window_manager, &options_menu, &save_settings](const bool fullscreen)
        {
            window_manager.window().set_fullscreen(fullscreen);
            options_menu.set_fullscreen(fullscreen);
            save_settings();
        };

        // Whether the star panel must be arranged again: at the start, when the window changes size, and when its
        // labels change, which can change its size.
        bool star_panel_changed = true;

        // At its size, in the top right corner, when it changed.
        const auto arrange_star_panel = [&star_panel, &interface_size, &star_panel_changed]
        {
            if (!star_panel_changed)
            {
                return;
            }

            const core::vec2 size = star_panel.preferred_size();

            star_panel.arrange({ interface_size().x - 16.0f - size.x, 16.0f }, size);

            star_panel_changed = false;
        };

        // A small character run by a behaviour tree, which patrols the yard and runs from the mouse.
        const auto wanderer_model = Wanderer::model();

        // The house's objects, each placed where the model file put it, which stands the house on the origin
        // with its door facing +z, and the wanderer.
        Scene scene;
        scene.add(house);
        scene.add(wanderer_model);

        Wanderer wanderer { scene.objects().back() };

        // A snowflake: a small, flattened, low sphere, white and barely shiny.
        const std::array<Model::made_part, 1> snowflake_parts
        {
            {
                {
                    Geometry::sphere(6, 3).transformed(math::mat4::scaling({ 0.06f, 0.02f, 0.06f })),
                    { .diffuse = { 0.9f, 0.92f, 0.95f }, .specular = { 0.02f, 0.02f, 0.02f }, .shininess = 8.0f }
                }
            }
        };

        const Model snowflake { "Snowflake", snowflake_parts };

        // Snow falls over the whole scene, drifting a little, and melts away soon after it lands. Flakes over the
        // house land on top of its walls, under the roof, so none fall into the room behind the windows.
        const auto walls = std::ranges::find(house.objects(), std::string_view { "House_Walls" }, &Model::object::name);

        if (walls == house.objects().end())
        {
            throw std::runtime_error("The house model has no House_Walls object, which the snow lands on");
        }

        const math::aabb walls_bounds = walls->bounds;
        const math::aabb scene_bounds = scene.bounds();

        ParticleSystem snow
        {
            snowflake,
            {
                .spread           = { scene_bounds.size().x, 0.0f, scene_bounds.size().z },
                .velocity_minimum = { -0.25f, -0.6f, -0.25f },
                .velocity_maximum = {  0.25f, -0.3f,  0.25f },
                .spin_minimum     = 1.0f,
                .spin_maximum     = 3.0f,
                .gravity          = 1.5f,
                .drag             = 1.5f,
                .rate             = 120.0f,
                .rest_time        = 2.5f,
                .fade_time        = 1.0f,
                .floor            = [walls_bounds](const float x, const float z)
                {
                    const bool over_house = x >= walls_bounds.minimum.x && x <= walls_bounds.maximum.x && z >= walls_bounds.minimum.z && z <= walls_bounds.maximum.z;

                    return over_house ? walls_bounds.maximum.y : 0.0f;
                }
            },
            // A fixed seed, so the snow falls the same way each run.
            2025
        };

        snow.set_position({ scene_bounds.centre().x, scene_bounds.maximum.y + 1.0f, scene_bounds.centre().z });
        snow.warm_up(std::chrono::seconds { 12 });

        const PipelineState pipeline { { .depth_test = true, .cull_back_faces = true, .srgb_framebuffer = true } };

        // The window is cleared of both color and depth each frame, in one clear.
        constexpr auto color_and_depth = static_cast<graphics::opengl::command_clear_buffer>(std::to_underlying(graphics::opengl::command_clear_buffer::color) | std::to_underlying(graphics::opengl::command_clear_buffer::depth));

        // See-through surfaces are drawn over the solid ones, blended, and hidden by them, but without hiding
        // anything themselves.
        const PipelineState see_through_pipeline { { .depth_test = true, .depth_write = false, .cull_back_faces = true, .srgb_framebuffer = true, .alpha_blending = true } };

        // Outlines show through whatever is in front of them.
        const PipelineState outline_pipeline { { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true } };

        // The gizmo is drawn over a cleared depth buffer, so it shows in front of the scene while its own handles
        // still hide each other. Its rings are seen from inside too, so no faces are culled.
        const PipelineState gizmo_pipeline { { .depth_test = true, .cull_back_faces = false, .srgb_framebuffer = true } };

        // Scaled and moved onto the box of the object under the mouse, and of the selected object.
        const Mesh box_edges { Geometry::box_edges() };

        // Yellow and white, in linear color.
        constexpr core::rgb hovered_color  { 1.0f, 0.75f, 0.0f };
        constexpr core::rgb selected_color { 1.0f, 1.0f, 1.0f };

        const Renderer renderer;

        // Sunlight from above, in front and slightly to the right.
        const directional_light sun
        {
            .direction = { -0.4f, -1.0f, -0.6f },
            .color     = { 1.0f, 0.95f, 0.9f },
            .intensity = 1.0f,
            .ambient   = 0.35f
        };

        // Fitted around the scene every frame, since the gizmo can move objects.
        ShadowMap shadow_map { opengl, { } };

        const platform::WindowEvents& window_events = window_manager.events();

        const auto window_aspect_ratio = [&window_events]
        {
            return static_cast<float>(window_events.width()) / static_cast<float>(window_events.height());
        };

        Camera camera
        {
            {
                .position     = { 10.0f, 8.0f, 18.0f },
                .target       = { 0.0f, 1.5f, 0.0f },
                .aspect_ratio = window_aspect_ratio()
            }
        };

        // Middle mouse drag orbits, Shift + middle mouse drag pans and the wheel zooms.
        OrbitCameraController camera_controller { camera, { } };

        // The showcase's camera moves. In the normal mode, K adds the camera where it is as a key at the end of the
        // repository's copy, and of the one beside the executable so --showcase plays it without building again.
        const std::filesystem::path showcase_path        = app_directory / "cinematics" / "showcase.txt";
        const std::filesystem::path showcase_source_path = (std::filesystem::path { SOURCE_DIRECTORY } / "cinematics" / "showcase.txt").make_preferred();

        // A new key goes this long after the last one, which can be changed in the file afterwards.
        constexpr std::chrono::duration<float> RECORDED_KEY_GAP { 4.0f };

        std::optional<CameraTimeline> showcase;
        std::chrono::duration<float>  showcase_time { };

        if (showcase_mode)
        {
            showcase.emplace(showcase_path);

            std::println("Playing the showcase {}: {} keys over {:g} seconds{}", showcase_path.string(), showcase->key_count(), showcase->end().count(), showcase->loops() ? ", looping" : "");
        }

        // Left click selects the object under the mouse, and the gizmo moves or turns it.
        Gizmo        gizmo { Gizmo::settings { } };
        SceneObject* selected { };

        TextRenderer text_renderer { opengl, { } };

        // The status in the top left corner, laid out again only when it changes, such as when the frame rate is
        // counted twice a second.
        std::optional<TextLayout> status_layout;

        // How far the gizmo has moved or turned the selected object, beside the handle being dragged.
        std::optional<TextLayout> gizmo_label;

        if (font_atlas)
        {
            status_layout.emplace(*font_atlas, "");
            gizmo_label.emplace(*font_atlas, "");
        }

        // The gizmo and the renderers are set up for the window's size and scale by the first frame.
        SpriteRenderer sprite_renderer { opengl, { } };

        // White with a black shadow one pixel down and right, so it reads on the sky and the grass alike. In
        // linear color.
        constexpr core::rgb text_color        { 1.0f, 1.0f, 1.0f };
        constexpr core::rgb text_shadow_color { 0.0f, 0.0f, 0.0f };

        const core::vec2 status_position { 16.0f, 12.0f };
        const core::vec2 shadow_offset   { 1.0f, 1.0f };

        // Frames are counted for half a second at a time, which keeps the number steady enough to read.
        constexpr std::chrono::duration<float> FRAME_RATE_PERIOD { 0.5f };

        auto  frame_count_start = std::chrono::steady_clock::now();
        int   frame_count       = 0;
        float frames_per_second = 0.0f;

        // The longest step the scene moves on by in one frame. A frame can last seconds, such as while the window is
        // dragged or resized, and then the scene slows down for that frame rather than jumping, or ending a showcase.
        constexpr std::chrono::duration<float> LONGEST_FRAME_STEP { 0.1f };

        // Draws the object's box as lines, turned and moved with the object. The edges go from (0, 0, 0) to
        // (1, 1, 1), so they are stretched to the box's size and moved to its smallest corner, in the model's
        // space.
        const auto draw_box = [&renderer, &box_edges](const SceneObject& object, const core::rgb& color)
        {
            const math::aabb& bounds = object.bounds();

            renderer.draw_unlit(box_edges, graphics::opengl::command_primitive::lines, color, object.transform() * math::mat4::translation(bounds.minimum) * math::mat4::scaling(bounds.size()));
        };

        // Everything is loaded, so the splash screen can fade out into the scene once it has been up long enough.
        splash.finish_loading();

        // The music starts under the logo, and plays round and round.
        if (music)
        {
            audio.play_music(*music, { .volume = 0.5f });

            std::println("Playing the music {}", music->path().string());
        }

        // Whether the menu was open at the last frame, to save the settings when it closes.
        bool menu_was_open = false;

        // The window size and display scale the camera, the gizmo, the overlays and the font were last set up for.
        // None yet, so the first frame sets them up.
        int   applied_width  = 0;
        int   applied_height = 0;
        float applied_scale  = 0.0f;

        // The fullscreen the menu's checkbox asked for. It is clicked after this frame's size was set up, so the
        // window switches at the start of the next frame, and this one is drawn at the size it started with.
        std::optional<bool> requested_fullscreen;

        while (window_manager.events().process())
        {
            // Read once, so everything in the frame agrees on when it is.
            const std::chrono::steady_clock::time_point now     = std::chrono::steady_clock::now();
            const std::chrono::duration<float>          elapsed = next_frame_time(now);

            platform::WindowInput& input = window_manager.input();

            // F11 and Alt+Enter switch between fullscreen and a window, at any time, as in most games. The Enter
            // of Alt+Enter is used up, so it doesn't also submit a text field or skip the splash screen.
            const bool alt_enter = input.is_key_down(platform::Key::Alt) && input.was_key_pressed(platform::Key::Enter);

            if (alt_enter)
            {
                input.consume_key_press(platform::Key::Enter);
            }

            if (input.was_key_pressed(platform::Key::F11) || alt_enter)
            {
                set_fullscreen(!window_manager.window().fullscreen());
            }
            else if (requested_fullscreen)
            {
                set_fullscreen(*requested_fullscreen);
            }

            requested_fullscreen.reset();

            // Escape opens and closes the options menu, unless it is skipping the splash screen or taking the
            // keyboard away from a text field. The showcase has no menu, so there it quits.
            if (input.was_key_pressed(platform::Key::Escape) && !splash.covers_window() && !star_panel.has_keyboard())
            {
                if (showcase)
                {
                    window_manager.events().request_close();
                    continue;
                }

                if (options_menu.is_open())
                {
                    options_menu.close();
                }
                else
                {
                    options_menu.open();

                    // The star panel isn't updated while the menu covers it, so it lets go of the mouse now.
                    star_panel.cancel_input();
                }
            }

            // Against the window's size now, so a switch made above, such as for F11, is set up for in this same
            // frame, which draws into the window at its new size.
            if (window_events.width() != applied_width || window_events.height() != applied_height || input.display_scale() != applied_scale)
            {
                const float scale = input.display_scale();

                // Its glyphs filled at the new size on the screen. Not at the start, which made it already.
                if (font_atlas && applied_scale != 0.0f && scale != applied_scale)
                {
                    make_font_atlas(scale);
                }

                camera.set_aspect_ratio(window_aspect_ratio());

                // The handles keep their size in interface pixels, like the rest of the interface.
                gizmo.set_viewport_height(static_cast<int>(std::lround(interface_size().y)));

                text_renderer.set_viewport_size(window_events.width(), window_events.height(), scale);
                sprite_renderer.set_viewport_size(window_events.width(), window_events.height(), scale);
                splash.set_viewport_size(window_events.width(), window_events.height());

                star_panel_changed = true;

                applied_width  = window_events.width();
                applied_height = window_events.height();
                applied_scale  = scale;
            }

            // While the splash screen hides the scene, it takes the input, and the scene stands still.
            if (splash.covers_window())
            {
                splash.update(input, elapsed);

                draw_splash();

                window_manager.context().swap_buffers();

                // The scene's frame rate is counted from when it shows.
                frame_count_start = now;
                frame_count       = 0;
                continue;
            }

            // Fading out over the scene, which is already running.
            splash.update(input, elapsed);

            ++frame_count;

            if (const std::chrono::duration<float> counted = now - frame_count_start; counted >= FRAME_RATE_PERIOD)
            {
                frames_per_second = static_cast<float>(frame_count) / counted.count();
                frame_count       = 0;
                frame_count_start = now;
            }

            // The splash screen above takes the whole time, as the time spent loading counts towards its minimum.
            const std::chrono::duration<float> step = std::min(elapsed, LONGEST_FRAME_STEP);

            const float frame_seconds = step.count();

            // The showcase's camera, from when the scene starts to show.
            if (showcase)
            {
                showcase_time += std::chrono::duration<float> { frame_seconds * showcase->speed() };

                // Kept within one play when it loops, so it keeps its precision however long it plays. The
                // timeline wraps the time the same way when sampling it.
                if (showcase->loops() && showcase->end() > std::chrono::duration<float>::zero())
                {
                    showcase_time = std::chrono::duration<float> { std::fmod(showcase_time.count(), showcase->end().count()) };
                }

                const CameraTimeline::pose pose = showcase->sample(showcase_time);

                camera.set_position(pose.position);
                camera.set_target(pose.target);

                if (!showcase->loops() && showcase_time >= showcase->end())
                {
                    window_manager.events().request_close();
                }
            }

            // The interface is placed in interface pixels.
            const core::vec2 window_size = interface_size();

            // Where the demo's panel of icons goes, in the bottom left corner.
            const core::vec2 panel_corner { 16.0f, window_size.y - 16.0f - static_cast<float>(panel_sprite.height) };

            // Where the demo's turning star goes, in the bottom right corner, level with the middle of the panel.
            const core::vec2 star_position
            {
                window_size.x - 16.0f - static_cast<float>(star_sprite.width) / 2.0f,
                panel_corner.y + static_cast<float>(panel_sprite.height) / 2.0f
            };

            // The interface gets the mouse first, so clicking it doesn't also select what is behind it.
            arrange_star_panel();

            // The interface is hidden in the showcase, so it takes no input either. The menu covers everything else
            // while it is open.
            if (!showcase)
            {
                options_menu.update(input, step, window_size);

                if (options_menu.fullscreen_toggled())
                {
                    requested_fullscreen = options_menu.fullscreen();
                }

                if (options_menu.quit_requested())
                {
                    window_manager.events().request_close();
                }

                if (!options_menu.has_input())
                {
                    star_panel.update(input, step);
                }
            }

            // Escape or Back closed the menu.
            if (menu_was_open && !options_menu.is_open())
            {
                save_settings();
            }

            menu_was_open = options_menu.is_open();

            // Whether the interface has the mouse or the keyboard, which the scene, the gizmo and shortcuts then
            // leave alone.
            const bool interface_has_mouse    = options_menu.has_input() || star_panel.has_mouse();
            const bool interface_has_keyboard = options_menu.has_input() || star_panel.has_keyboard();

            // After the interface, so the wheel and drags that start over it, or while the menu is open, are left
            // to it.
            if (!showcase)
            {
                camera_controller.update(input, camera, interface_has_mouse);
            }

            if (!showcase && input.was_key_pressed(platform::Key::K) && !interface_has_keyboard)
            {
                try
                {
                    const std::chrono::duration<float> time = CameraTimeline::record(showcase_source_path, camera, RECORDED_KEY_GAP);

                    std::filesystem::create_directories(showcase_path.parent_path());
                    std::filesystem::copy_file(showcase_source_path, showcase_path, std::filesystem::copy_options::overwrite_existing);

                    std::println("Recorded a showcase key at {:g} seconds in {}", time.count(), showcase_source_path.string());
                }
                catch (const std::exception& exception)
                {
                    std::println(stderr, "Couldn't record a showcase key: {}", exception.what());
                }
            }

            if (star_name_field != nullptr && (star_name_field->submitted() || rename_button->clicked()))
            {
                const std::string name = star_name_field->text();

                star_title_label->set_text(name.empty() ? std::string { DEFAULT_STAR_NAME } : name);
                star_panel_changed = true;

                std::println("Named the star '{}'", name);
            }

            if (spin_button.clicked())
            {
                star_spinning = !star_spinning;
                spin_button.set_label(star_spinning ? "Stop" : "Spin");
                star_panel_changed = true;
            }

            if (reverse_button.clicked())
            {
                star_direction = -star_direction;
            }

            if (slower_button.clicked() || faster_button.clicked())
            {
                star_speed = std::clamp(slower_button.clicked() ? star_speed / 2.0f : star_speed * 2.0f, SLOWEST_STAR_SPEED, FASTEST_STAR_SPEED);

                if (star_speed_label != nullptr)
                {
                    star_speed_label->set_text(star_speed_text());
                    star_panel_changed = true;
                }
            }

            arrange_star_panel();

            if (star_spinning)
            {
                star_angle = std::fmod(star_angle + star_direction * frame_seconds * star_speed * 2.0f * core::pi, 2.0f * core::pi);
            }

            // A drag started on the gizmo keeps the mouse until it ends, even over the interface, so it sees the
            // button released wherever that happens.
            const bool gizmo_dragging = selected != nullptr && gizmo.dragging();

            // From the camera through the mouse.
            std::optional<math::ray> mouse_ray;

            if (!showcase && input.has_mouse_position() && (!interface_has_mouse || gizmo_dragging))
            {
                const auto [x, y] = mouse_screen_point(input, window_events);

                mouse_ray = camera.ray_through(x, y);
            }

            // The gizmo gets the mouse first, so grabbing a handle doesn't also select what is behind it.
            // Typing in a text field leaves the gizmo's keys alone too.
            const bool gizmo_has_mouse = selected != nullptr && (gizmo_dragging || (!interface_has_mouse && !interface_has_keyboard)) && gizmo.update(input, mouse_ray, camera, *selected);

            // The object under the mouse.
            std::optional<ray_hit> hovered;

            if (mouse_ray && !gizmo_has_mouse)
            {
                hovered = scene.raycast(*mouse_ray);
            }

            if (!showcase && !gizmo_has_mouse && !interface_has_mouse && input.was_mouse_button_pressed(platform::MouseButton::Left))
            {
                selected = hovered ? hovered->object : nullptr;

                if (selected != nullptr)
                {
                    std::println("Selected {} at a distance of {:.2f}", selected->name(), hovered->distance);
                }
                else
                {
                    std::println("Selected nothing");
                }
            }

            // The wanderer runs from where the mouse points on the ground, and stops while the gizmo drags it.
            {
                std::optional<math::vec3> threat;

                if (mouse_ray)
                {
                    if (const std::optional<float> distance = mouse_ray->intersect_plane({ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }))
                    {
                        threat = mouse_ray->point_at(*distance);
                    }
                }

                wanderer.set_threat(threat);
                wanderer.update(step, selected == &wanderer.object() && gizmo.dragging());
            }

            snow.update(step);

            // From the demo's star, which moves with the bottom right corner of the window.
            sparkles.set_position(star_position);
            sparkles.update(step);

            shadow_map.fit(sun, scene.bounds());

            // Applied before clearing, since the sRGB conversion also applies to the clear color.
            pipeline.apply();

            renderer.set_camera(camera);
            renderer.set_light(sun, shadow_map);

            // First the scene's depth as the sun sees it. See-through surfaces cast no shadow, and neither does the
            // snow, whose flakes are too small for their shadows to show.
            shadow_map.begin();
            shadow_program.use();
            renderer.draw_solid(scene);

            // Then the scene from the camera, into the window, lit where the shadow map shows nothing in the way.
            Framebuffer::bind_window(opengl, window_events.width(), window_events.height());

            // A light sky blue, in linear color: (0.69, 0.77, 0.87) on screen once converted to sRGB.
            graphics::opengl::Commands::clear_color(0.434f, 0.554f, 0.729f, 1.0f);
            graphics::opengl::Commands::clear(color_and_depth);

            shader_program.use();
            shadow_map.bind(ShaderBindings::SHADOW_MAP_UNIT);
            renderer.draw_solid(scene);
            snow.draw_solid(renderer);

            see_through_pipeline.apply();
            renderer.draw_see_through(scene, camera);
            snow.draw_see_through(renderer, camera);

            outline_pipeline.apply();
            unlit_program.use();

            if (selected != nullptr)
            {
                draw_box(*selected, selected_color);
            }

            if (hovered && hovered->object != selected)
            {
                draw_box(*hovered->object, hovered_color);
            }

            if (selected != nullptr)
            {
                gizmo_pipeline.apply();
                graphics::opengl::Commands::clear(graphics::opengl::command_clear_buffer::depth);

                gizmo.draw(renderer, camera, *selected);
            }

            overlay_pipeline.apply();

            // The showcase shows only the scene.
            if (!showcase)
            {
                // The demo: a panel in the bottom left corner with icons on it and a turning star in the bottom right
                // one, throwing sparkles, when they are shown, and the panel that controls the star.
                sprite_program.use();

                if (show_icons.checked())
                {
                    const float panel_middle = panel_corner.y + static_cast<float>(panel_sprite.height) / 2.0f;

                    const std::array<SpriteRenderer::sprite_draw, 5> demo
                    {{
                        { .sprite = &panel_sprite, .placement = { .position = panel_corner, .pivot = { 0.0f, 0.0f } } },
                        { .sprite = &heart_sprite, .placement = { .position = { panel_corner.x + 40.0f, panel_middle } } },
                        { .sprite = &coin_sprite,  .placement = { .position = { panel_corner.x + 100.0f, panel_middle } } },
                        { .sprite = &gem_sprite,   .placement = { .position = { panel_corner.x + 160.0f, panel_middle } } },
                        { .sprite = &star_sprite,  .placement = { .position = star_position, .rotation = star_angle } }
                    }};

                    sprite_renderer.add(sprite_atlas, demo);
                    sparkles.draw(sprite_renderer);
                }

                star_panel.draw_sprites(sprite_renderer);

                // The demo and the star panel, in one draw call.
                sprite_renderer.draw();

                if (font_atlas)
                {
                    text_program.use();

                    // Only while it shows. set_text lays the text out again only when it changed.
                    if (show_status.checked())
                    {
                        const std::string status = std::format("{:.0f} FPS\nGizmo: {}\nSelected: {}\nHovered: {}\nWanderer: {}",
                            frames_per_second,
                            gizmo.mode() == GizmoMode::Translate ? "move (W)" : "rotate (E)",
                            selected != nullptr ? selected->name() : "nothing",
                            hovered ? hovered->object->name() : "nothing",
                            wanderer.activity());

                        status_layout->set_text(status);

                        text_renderer.add(*status_layout, status_position + shadow_offset, text_shadow_color);
                        text_renderer.add(*status_layout, status_position, text_color);
                    }

                    if (selected != nullptr)
                    {
                        if (const std::optional<Gizmo::drag_amount> amount = gizmo.dragged(camera, *selected))
                        {
                            if (const std::optional<core::vec2> point = camera.screen_point(amount->anchor))
                            {
                                gizmo_label->set_text(amount->label());

                                // Up and to the right of the handle, kept inside the window.
                                const core::vec2 anchor { (point->x + 1.0f) / 2.0f * window_size.x, (1.0f - point->y) / 2.0f * window_size.y };
                                const core::vec2 label_offset { 14.0f, -14.0f - gizmo_label->size().y };

                                const core::vec2 label_position
                                {
                                    std::clamp(anchor.x + label_offset.x, 4.0f, std::max(4.0f, window_size.x - gizmo_label->size().x - 4.0f)),
                                    std::clamp(anchor.y + label_offset.y, 4.0f, std::max(4.0f, window_size.y - gizmo_label->size().y - 4.0f))
                                };

                                // Like the status text, which reads on the sky and the scene alike.
                                text_renderer.add(*gizmo_label, label_position + shadow_offset, text_shadow_color);
                                text_renderer.add(*gizmo_label, label_position, text_color);
                            }
                        }
                    }

                    star_panel.draw_text(text_renderer);

                    // Everything added above, in one draw call.
                    text_renderer.draw();
                }

                // The menu over everything, its sprites then its text.
                if (options_menu.is_open())
                {
                    sprite_program.use();
                    options_menu.draw_sprites(sprite_renderer, window_size);
                    sprite_renderer.draw();

                    if (font_atlas)
                    {
                        text_program.use();
                        options_menu.draw_text(text_renderer);
                        text_renderer.draw();
                    }
                }
            }

            if (!splash.finished())
            {
                draw_splash();
            }

            window_manager.context().swap_buffers();
        }

        // Also when the app closes with the menu open, such as from Quit.
        if (menu_was_open)
        {
            save_settings();
        }
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "{}", exception.what());
        show_fatal_error(exception.what());

        return 1;
    }

    return 0;
}
