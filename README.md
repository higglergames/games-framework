# Games Framework

A small C++23 game framework for Windows, written without external libraries, and a demo scene built on it: a house
in a snowy yard, lit by the sun with shadows, with a character that runs from the mouse, an interface and sound.

## Building

You need:

- Windows, with a graphics card and driver for OpenGL 4.6;
- Visual Studio with C++23 support, for its compiler and build tools;
- CMake 4.4 or newer.

The modules are git submodules, so clone with them:

```
git clone --recurse-submodules https://github.com/higglergames/games-framework.git
```

In a clone made without them, fetch them with `git submodule update --init`.

Then configure once, and build either configuration:

```
cmake --preset default
cmake --build --preset debug
cmake --build --preset release
```

The executable is `build/code/Debug/games_framework.exe` or `build/code/Release/games_framework.exe`. Each build
copies the shaders, models, fonts, sprites, sounds, splash screen and cinematics next to it, so it runs from there.

## Running

Run the executable. After the splash screen, the scene shows with the demo interface.

| Input | Does |
|---|---|
| Middle mouse drag | Turns the camera around the scene |
| Shift + middle mouse drag | Moves the camera sideways |
| Mouse wheel | Zooms in and out |
| Left click | Selects the object under the mouse |
| Drag a gizmo handle | Moves or turns the selected object |
| W / E | Switches the gizmo to moving / turning |
| K | In Debug builds: adds the camera's place as a key at the end of the showcase |
| Escape | Opens and closes the options menu |
| Tab / arrows, Enter / Space | In the options menu: moves between its controls, clicks; Left and Right move a slider |
| F11, or Alt + Enter | Switches between a window and fullscreen |

The panel in the top right corner controls the turning star in the bottom right one. The game writes to its own folder,
`%LOCALAPPDATA%\Games Framework`, so it also runs from a folder it can't write to, such as Program Files. Only the
showcase keys recorded with K in Debug builds go elsewhere (see below). The player's settings, such as the volumes and
fullscreen, are saved in the game's folder, in `settings.txt`. Fonts and sprites are packed into atlases the first time,
and cached in `cache/` there. Without a console, as in Release, the messages and warnings the app prints go to `log.txt`
there instead, written anew each run.

### The showcase

```
games_framework.exe --showcase
```

plays `cinematics/showcase.txt`: the camera flies along its keys, with only the scene on the screen, as a demo reel.
Escape quits it. The file describes its own format. In Debug builds, K in the normal mode adds keys to it, both to the
repository's copy and to the one next to the executable, so the next `--showcase` plays them without building again.

## Layout

| Folder | Holds |
|---|---|
| `code/game_engine` | The engine: windows and input, OpenGL wrappers, rendering, shadows, sprites and text, the interface controls, particles, audio, file formats and the camera |
| `code/game` | The demo itself: its window and loop, the scene, the wandering character, choosing and moving objects, the options menu and the showcase |
| `code/main.cpp` | Finds the app's and the user's folders, starts the log, and runs the demo |
| `modules` | Libraries of their own, each a git submodule (see below) |
| `shaders`, `models`, `fonts`, `sprites`, `sounds`, `splash`, `cinematics` | The data the demo loads at run time |

### Modules

| Module | Holds |
|---|---|
| `graphics` | The OpenGL layer the engine draws through: its types, constants, functions and their loader, and the `Object`, `Buffer`, `VertexArray`, `Commands`, `Pipeline` and `Context` classes |
| `mathematics` | Basic maths types, such as `vec2` and `rgb`, and constants such as `math::pi` |
| `platforms`, `physics`, `resources` | Placeholders for later, not built yet |

The modules are header-only libraries, each with its own precompiled header for the standard library. The engine is
moving its OpenGL code into the graphics module one part at a time, so some of it still lives in `code/game_engine`.
