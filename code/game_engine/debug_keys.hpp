#pragma once

#include "game_clock.hpp"
#include "opengl/opengl_functions.hpp"
#include "platforms/window_input.hpp"

// Keys for looking at a moment of the game while making it, in Debug builds only. In the others they do nothing, and the
// game's time is the time that passes.
//
//     F5    pauses the game's time, or lets it go on
//     F6    moves it on by one frame, and stays paused
//     F7    halves its speed, down to a sixteenth
//     F8    doubles it, up to the usual speed
//     F9    saves the window as a PNG, without the desktop or the mouse
//
// The game still draws and takes input while it is paused, so its camera and buttons work, but what a click starts only
// moves with its time. Sound isn't slowed down.
class DebugKeys
{
public:
    // Pictures go in the folder, which is made for the first one, as screenshot_001.png and on, never over one there.
    explicit DebugKeys(std::filesystem::path screenshots_directory);

    // Acts on the keys pressed, and gives the game's time for a frame that took elapsed, 0 or more. Call it once a frame,
    // and move everything in the game on by what it gives.
    [[nodiscard]] std::chrono::duration<float> update(const platform::WindowInput& input, std::chrono::duration<float> elapsed);

    // Saves the picture F9 asked for. Call it once everything in the frame is drawn, just before the buffers are swapped,
    // with the size of the window's drawing area. It draws into the window from then on. A picture that can't be saved is
    // logged.
    void finish_frame(const OpenGLFunctions& opengl, int width, int height);

private:
    // The first name after the last picture that no file has.
    [[nodiscard]] std::filesystem::path next_screenshot_path();

    std::filesystem::path m_screenshots_directory;
    int                   m_screenshot_number { };
    bool                  m_screenshot_asked  { };

    // Whether the last frame saved a picture, which takes long enough for the game to jump ahead after it.
    bool m_screenshot_saved { };

    GameClock m_clock;
};
