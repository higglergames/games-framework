#pragma once

#include "platforms/window_input.hpp"

// A game, as an Application runs it: a class for each game implements these calls. Its constructor loads everything it
// needs, while the splash screen shows, and takes the Application to get at the window, the sound and the folders.
class Game
{
public:
    virtual ~Game() = default;

    Game(const Game&)            = delete;
    Game& operator=(const Game&) = delete;

    // Sets the game up for a window of width by height pixels at the interface scale (see WindowInput::interface_scale):
    // its camera's aspect ratio, its renderers' viewport and its fonts. Called before the first update, and again
    // whenever one of them changes.
    virtual void resize(int width, int height, float interface_scale) = 0;

    // Moves the game on by elapsed, at most 0.1 seconds, following the input. Called once a frame, from when the splash
    // screen starts to show the game behind it.
    virtual void update(platform::WindowInput& input, std::chrono::duration<float> elapsed) = 0;

    // Draws the game into the window, after each update. It binds the window and clears it itself, as a game may draw
    // elsewhere first, such as its shadows.
    virtual void draw() = 0;

protected:
    Game() = default;
};
