#include "application.hpp"
#include "game/demo.hpp"

int main(const int argc, char* argv[])
{
    const std::vector<std::string_view> arguments(argv + 1, argv + argc);

    const auto showcase = std::ranges::contains(arguments, std::string_view { "--showcase" });

    const Application::settings settings
    {
        .name          = "Games Framework",
        .title         = showcase ? "Games Framework - Showcase" : "",
        .design_width  = 1280,
        .design_height = 720,

        // Going fullscreen to record the showcase doesn't change how the app next starts.
        .save_settings = !showcase
    };

    return Application::run(settings, [showcase](Application& application)
    {
        return std::make_unique<Demo>(application, showcase);
    });
}
