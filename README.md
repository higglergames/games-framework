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

## Testing a game

The framework has no tests of its own, but a game can make a program of its tests, which `ctest` runs. It calls
`enable_testing()` in its root `CMakeLists.txt`, before it adds the folder of its tests, whose `CMakeLists.txt` is:

```cmake
include(${PROJECT_SOURCE_DIR}/code/game_engine/testing/test_executable.cmake)

add_test_executable(${PROJECT_NAME}_tests main.cpp board_tests.cpp ${PROJECT_SOURCE_DIR}/code/game/board.cpp)
```

The sources are the tests, with a `main()` that runs a `TestSuite`, and the `.cpp` files they need. The checks are in
`code/game_engine/testing/test_suite.hpp`.

## Running

Run the executable. After the splash screen, the scene shows with the demo interface.

| Input | Does |
|---|---|
| Middle mouse drag | Turns the camera around the scene |
| Shift + middle mouse drag | Moves the camera sideways |
| Mouse wheel | Zooms in and out |
| Left click | Selects the object under the mouse |
| Left click on the front door's knob | Opens the door, or closes it |
| Drag a gizmo handle | Moves or turns the selected object |
| W / E | Switches the gizmo to moving / turning |
| K | In Debug builds: adds the camera's place as a key at the end of the showcase |
| F5 | In Debug builds: pauses the demo's time, or lets it go on. The camera still moves |
| F6 | In Debug builds: moves the paused demo on by one frame |
| F7 / F8 | In Debug builds: halves the demo's speed / doubles it, up to the usual one |
| F9 | In Debug builds: saves a picture of the window in `screenshots/` in the game's folder |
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
| `code/game` | The demo itself: `Demo`, the scene, the wandering character, choosing and moving objects, the options menu and the showcase |
| `code/main.cpp` | Runs the demo in an `Application` |
| `modules` | Libraries of their own, each a git submodule (see below) |
| `shaders`, `models`, `fonts`, `sprites`, `sounds`, `splash`, `cinematics` | The data the demo loads at run time |

### Making a game

A game is a class derived from `Game`, with three calls: `resize`, `update` and `draw`. `Application` runs it: it has the
window, the splash screen, fullscreen, the player's settings, the sound, the game's folder, the log and the loop, so
`main()` is only its name and how to make it:

```cpp
int main()
{
    return Application::run({ .name = "Tic-Tac-Toe" }, [](Application& application)
    {
        return std::make_unique<TicTacToe>(application);
    });
}
```

`code/main.cpp` and `Demo` in `code/game` are an example.

The game's icon is `icon/icon.png`, of at least 256 x 256 pixels: the build puts it in the executable at every size Windows
needs, and the window and the taskbar show it. Without one, as in the demo, they show Windows' default. Run
`cmake --preset default` again after adding it. `add_app_icon` in `code/CMakeLists.txt` takes a second picture for the
sizes up to 32 pixels, where details blur: give it a plainer one, or the same one, as the demo does.

### An interface from a file

A game can describe how its interface looks in a text file, instead of in its code: its fonts, colors, button styles and
screens of controls. `InterfaceLayout` makes the controls, and the game finds them by name and says what they do. The
format is described at the top of `code/game_engine/files/interface_file.hpp`. The demo's own interface is still made
in code.

`ValuesFile` does the same for a game's own numbers, such as how long a piece takes to drop, and can check them as it
gives them: a number above 0, a share from 0 to 1, a time or a camera pose. In Debug builds, a `FileWatcher` can read
either file again each time it is saved, so changes show while the game runs.

### Texts in other languages

`LanguageTexts` reads the game's texts from a file for each language, by name (`menu.easy Easy`), and shows the English one
where a language doesn't have it yet. An interface file names a text instead of writing it (`text menu.easy`), and
`InterfaceLayout::set_texts` switches the language while the game runs. The fonts then hold every character the texts
use, so the font file must have them. The files are described at the top of
`code/game_engine/files/language_texts.hpp`.

`Languages` handles the choice for a game, which gives it the folder with the files and the languages it has. It starts in
the player's language, or else the one Windows is in, or else English. `next` changes to the next one and keeps it in the
player's settings, and `reload` reads the files again when one is saved.

### Modules

| Module | Holds |
|---|---|
| `graphics` | The OpenGL layer the engine draws through: its types, constants, functions and their loader, and the `Object`, `Buffer`, `VertexArray`, `Commands`, `Pipeline`, `Context`, `Sampler` and `Texture` classes |
| `mathematics` | Basic maths types, such as `vec2` and `rgb`, and constants such as `math::pi` |
| `utilities` | `utf8`, which turns UTF-8 text into characters or a path and back, `File`, which reads a whole file, and `Logger` |
| `platforms` | The window's base class, and the part of it for Windows |
| `physics`, `resources` | Placeholders for later, not built yet |

The modules are header-only libraries, except `platforms`, which is a static library, each with its own precompiled
header for the standard library. The engine is moving its OpenGL code into the graphics module one part at a time, so
some of it still lives in `code/game_engine`.
