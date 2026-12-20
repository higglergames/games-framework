# Code review by Fable: `0.0.1`

This review covers the `0.0.1` branch at `1cfaf76` ("Fix review items in the engine's file formats and UI"): the build files, `code/main.cpp`, `code/game`, `code/game_engine`, the shaders, and the graphics and mathematics modules. It comes after `REVIEW_MAC.md` and `REVIEW_WIN.md`, and it lists only what those two don't: none of their open items is repeated here. Like them, it lists **improvements to the existing code only**.

Line numbers refer to `1cfaf76`.

Every finding has an ID: `F`, then the area, then a number. Findings from the earlier reviews keep their `M-` and `W-` IDs, and section 1 says where those reviews no longer match the code.

| Area | Code |
| --- | --- |
| Project, build and modules | `BLD` |
| Application loop (`main.cpp`) | `LOOP` |
| Game code (`code/game`) | `GAME` |
| Window and platform layer | `WIN` |
| OpenGL layer, graphics module and shaders | `GL` |
| File formats and decoders | `FMT` |
| UI, text and sprites | `UI` |
| Mathematics and behaviour trees | `CORE` |

## How it was checked

Five reviewers read the code in parallel, one per group of areas, and each read both earlier reviews first. Where a claim could be tested without the game's window, it was: small test programs compiled the engine's own `.cpp` files unchanged. A row that starts with **Confirmed by running** or **Confirmed by building** was reproduced that way. Every other row comes from reading and tracing the code, and its main claim was then checked against the source a second time.

| Check | Result |
| --- | --- |
| The game itself | **Not run, and not rebuilt.** Nothing here was seen in the window. The findings about input, the gizmo, DPI and resizing are traced through the code, not pressed. |
| PNG reader, against generated files | 420 files matched the expected pixels exactly: every colour type and bit depth, interlaced and not, with and without tRNS, a random filter per row, split IDAT, zlib levels 0 to 9. 400 real PNGs also loaded. |
| zlib, both ways, against Python's zlib | `Zlib::decompress` matched on 480 streams (stored, fixed and dynamic blocks, small windows, a flush in the middle). Python decompressed `Zlib::compress` output for 15 inputs, including repeats at distances 32,767 to 32,769. |
| TrueType reader, on `C:\Windows\Fonts` | All 130 fonts load, the 4 symbol fonts since the fix. The outlines' bounds agree with the fonts' own glyph boxes, except in 4 composite glyphs where the font's box disagrees with its own data. |
| Glyph rasterizer | Over 20,000 random convex polygons, the total coverage equals the polygon's area to within 0.05 pixel. |
| WAV reader | All 70 files in `C:\Windows\Media` load. |
| Hostile files | Crafted, not random: an Ogg file of 437 bytes, a font of 2.6 MB and a PNG of 68 bytes, all since fixed. |
| Behaviour tree | Probe actions that count starts, ticks, finishes and aborts: the reactive selector and sequence, the parallel policies, timeout, cooldown, repeat and retry all behave as documented. |
| Wanderer | The real `wanderer.cpp`, driven without a window: it patrols normally from the front, and gets stuck behind the house (`F-GAME-01`). |
| Picking, gizmo and camera maths | Run with the real `Camera`, `ray` and `aabb` code at 1920 x 1080. `gizmo.cpp` itself needs OpenGL, so its maths was reproduced, not called. |
| Easing, `Tween` and `Timeline` | All 16 curves are exactly 0 at 0 and 1 at 1. Timelines with equal key times, single keys and closed loops give no NaN. |
| Shader `#line` numbers | Run on the installed driver (NVIDIA 621.47): an error on a file's line 7 is reported as line 7. |
| OpenGL constants | Each of the about 85 constants under "TODO verify the constants below" was compared with the OpenGL registry. All match. |
| The graphics module on its own | A file with only the module's PCH and headers doesn't compile (`F-GL-02`). |
| Audio | **Not played.** No device was unplugged. The audio findings are from reading. |
| Other hardware | Only this machine: one NVIDIA card, one monitor at 100%, code page 1252. |
| AddressSanitizer | Not run, as in the Windows review. The test programs were Release builds, so an out-of-bounds read might not have shown. |

## Overall

The code is in good shape, and better than the two earlier reviews found it. None of the five reviewers found a crash, a memory error, a data race or wrong rendering maths in the frame. The decoders decode every valid file that was tried, bit for bit where there was something to compare with.

What is new falls into a few groups:

- **Things the demo's own user meets.** The wanderer gets stuck behind the house (`F-GAME-01`). Hover sticks when the mouse leaves the window (`F-WIN-02`).
- **The machine it runs on.** No vertical sync is asked for (`F-LOOP-02`), the Release exe needs the Visual C++ redistributable (`F-BLD-01`), and laptops start it on the integrated GPU (`F-WIN-06`).
- **The modules.** The graphics module depends on the engine for its standard headers, which it shouldn't (`F-GL-02`).
- **Project rules.** The rules hold almost everywhere. The one slip left is member order (`F-FMT-13`). No default argument was found anywhere.

Many of the low rows can't be reached from the game today; each row says so where that is the case.

---

## 1. Where the earlier reviews no longer match the code

The open items of `REVIEW_MAC.md` and `REVIEW_WIN.md` were checked against `1cfaf76`. None of them is fully fixed. These need a correction:

| ID | Today |
| --- | --- |
| `M-BLD-09` | Partly out of date: `modules/graphics/graphics/opengl` now holds 17 headers. Only `graphics/vulkan` and the platforms folders are empty. |
| `M-BLD-10` | Partly out of date: the mathematics module now has `vec2`, `vec4` and `pi` beside `rgb`. The split remains, and the engine now mixes `core::vec2` with `math::vec3`. |
| `M-GL-09`, `M-GL-13` | The counts changed: `Buffer` and `VertexArray` are now the module's `Object`s. Six `OpenGLObject` wrappers remain. |

The other open items still stand as written, at new line numbers. The ones looked up: `M-GL-04` the module's `buffer.hpp:23-31`; `M-BLD-15` `code/CMakeLists.txt:28`; `W-UI-11` `code/game/demo.cpp:244`, `:258`; `W-AUD-08` `vorbis_decoder.cpp:264-327`; `W-AUD-15` `audio.cpp:427-433`.

---

## 2. Project, build and modules

| ID | Problem | Fix |
| --- | --- | --- |
| `F-BLD-01` | The Release build, the one "for players", links the C++ runtime dynamically: the exe imports `msvcp140.dll`, `msvcp140_atomic_wait.dll`, `vcruntime140.dll` and `vcruntime140_1.dll`. On a PC without the Visual C++ redistributable it fails before `main()`, with a system "DLL was not found" box rather than the game's own. Nothing in the README says it is needed. (`code/CMakeLists.txt:10-17`; no `MSVC_RUNTIME_LIBRARY` anywhere) | Link the runtime statically: `MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"`. Or document the redistributable. |
| `F-BLD-02` | The asset copy only adds and updates files, so one deleted or renamed in the repository stays next to the executable. `build/code/Debug/shaders` still has `outline.vert` and `outline.frag`, which are gone from `shaders/`. For sprites it matters: `SpriteAtlas` packs every `.png` under `sprites/`, so a removed or renamed sprite stays in the atlas, and "file missing" bugs hide until a clean build. (`code/CMakeLists.txt:31-39`) | Mirror the folders instead of copying into them, for example with a small Python sync script run by the target. |
| `F-BLD-03` | The sources are UTF-8 without a BOM, and MSVC isn't told so (no `/utf-8`). The one non-ASCII literal, `" » "` in `Wanderer::activity`, only reaches the binary intact because the build machine's code page happens to pass the bytes through. On another code page it changes or warns (C4819). (`code/CMakeLists.txt:20-21`, `code/game/wanderer.cpp:335`, `:352`) | Add `/utf-8` to the MSVC options. |
| `F-BLD-04` | Every module puts its own root on the include path, and each has a top-level `core/` folder, so all modules share one `core/...` include namespace. `core/headers.hpp` already exists twice (graphics and mathematics). The first time two modules have a file of the same name under `core/`, `#include "core/x.hpp"` silently takes whichever module comes first. The engine's own `platforms/` and `mathematics/` folders will collide with `modules/platforms/platforms/` the same way. (`modules/graphics/core/CMakeLists.txt:2`, `modules/mathematics/core/CMakeLists.txt:2`, `code/game_engine/CMakeLists.txt:7`) | Give each module a unique first path component and namespace, such as `mathematics/...` and `mathematics::`. |
| `F-BLD-05` | The modules are separate repositories, but none can be configured or checked on its own: no `cmake_minimum_required`, no `cxx_std_23` on the INTERFACE targets, and no translation unit. A module header is only ever compiled through the engine files that happen to include it, so `core/vec4.hpp` and `core/functions.hpp` are compiled only if something uses them. (`modules/graphics/CMakeLists.txt:1`, `modules/mathematics/CMakeLists.txt:1`) | Add to each module a small check target that compiles one `.cpp` including every header, plus `cmake_minimum_required` and `target_compile_features(... INTERFACE cxx_std_23)`. |
| `F-BLD-06` | Four texts no longer match the code. The README says the mathematics module has `core::PI`; the code has `core::pi`. The README's graphics row lists "Commands and Pipeline", but the module also has `Object`, `Buffer` and `VertexArray`. A CMake comment says `headers.hpp` precompiles "the standard library and Windows headers", but `windows.h` comes only through the graphics module's PCH. `wanderer.hpp:53` gives the status example "Walk to the next spot (the right side)", while the code prints "Walk to the right side". (`README.md:75-79`, `code/game_engine/CMakeLists.txt:9`, `code/game/wanderer.hpp:53`) | Correct them. |

## 3. Application loop (`main.cpp`)

| ID | Problem | Fix |
| --- | --- | --- |
| `F-LOOP-02` | There is no vertical sync and no frame limiter: nothing sets a swap interval, and the loop never sleeps. With the driver's vsync off or "application controlled", this small scene runs at thousands of frames a second, with a CPU core and the GPU at 100%. Behind another app's window the game now holds itself to 20 frames a second; the active window still has no limit. (`code/game/game.cpp:129-228`, `platforms/window_context.cpp:64-136`) | Load `wglSwapIntervalEXT` and set 1 after making the context, perhaps as a setting. |
| `F-LOOP-03` | `std::println` throws when the write fails, and only "no stream at all" is handled. If stdout is a pipe that later breaks, as when the launcher or IDE that started the game closes it, the next click in the scene ("Selected ...") throws out of the loop and ends the game, for a log line. In the `catch` block the `println` comes before `show_fatal_error`, so with a broken stderr the second throw escapes: `std::terminate`, and no message box. (`code/game/showcase.cpp:58`, `code/game/star_demo.cpp:218`, `code/game/selection.cpp:54`, `:58`, `main.cpp:131-134`) | Log through one small `Logger` class that swallows write failures, and show the box first in the `catch`. |
| `F-LOOP-04` | A click on the menu's Back button can also change the scene's selection. When the press and the release arrive in one frame (a touchpad tap, whose down and up usually arrive together, or a quick click during a hitch), the menu closes inside `OptionsMenu::update`, `interface_has_mouse` is already false in that same frame, and the selection code still sees the press: the object behind the button is selected, or the selection is dropped, or the gizmo starts a drag on a handle behind the button. (`code/game/demo.cpp:166-182`, `:190`, `code/game/selection.cpp:48-59`) | Read `options_menu.has_input()` once, before the update, and use that for the rest of the frame. |
| `F-LOOP-05` | `Gizmo::update` is the only place that reads W and E and resets the hovered handle, and `Selection::update` calls it only with an object selected and the mouse off the interface. So W and E do nothing while the mouse rests on the star panel, or with nothing selected, although the status line shows the mode. And moving from a gizmo handle straight onto the panel, or opening the menu over a handle, leaves that handle drawn highlighted. (`code/game/selection.cpp:39`, `gizmo.cpp:75-96`) | Read the mode keys in `Selection`, and clear the gizmo's hover when the interface has the mouse. |

## 4. Game code (`code/game`)

| ID | Problem | Fix |
| --- | --- | --- |
| `F-GAME-01` | **Confirmed by running.** The wanderer gets stuck for good behind the house. `WalkToSpot` walks in a straight line, and `walk()` pushes a step that enters the house's box back out the shortest way. Against the back wall that only resets z, so it slides along the wall to the spot's x and then walks into the wall forever. Chase or drag it behind the house while its spot is "the front door": the status reads "Patrol » Walk to the front door" for ever, at (0, -2.97). The real `wanderer.cpp`, herded behind the house and then left alone, stood there for all 120 simulated seconds. The patrol's own legs never go behind the house, so it takes the chase or the gizmo, which is the demo's main interaction. (`wanderer.cpp:380-409`, `:98-115`) | Go round the box: walk to the nearest free corner first when the straight line crosses the house. Or give `WalkToSpot` a timeout that picks the next spot. |
| `F-GAME-03` | After the gizmo lets the wanderer go, only its height comes back gradually. Released outside the yard or inside the house, the first `walk()` step clamps it, so it jumps up to several units in one frame. And `LookAround::on_abort` restores `m_heading` without calling `place()`, so a wanderer that is interrupted mid-look and then stands "Too tired" is drawn facing the half-turned way until its next step. (`wanderer.cpp:291-315`, `:380-409`, `:190-193`) | Walk back at walking speed, and call `place()` in `on_abort`. |
| `F-GAME-04` | `struct spot` and `SPOTS` are declared at global scope, after the file's anonymous namespace ends at line 57, so `spot` has external linkage. Another translation unit that defines a global `spot` with different members would be an ODR violation, with no diagnostic. A lambda at line 266 also declares a local named `spot`, which hides the type. (`wanderer.cpp:60-79`, `:266`) | Move both into the anonymous namespace, and rename the local. |

## 5. Window and platform layer

| ID | Problem | Fix |
| --- | --- | --- |
| `F-WIN-02` | The mouse position is never forgotten. `has_mouse_position()` turns true at the first `WM_MOUSEMOVE` and never false again, and the window doesn't track the mouse leaving (no `TrackMouseEvent`, no `WM_MOUSELEAVE`). Move the mouse out of the window, or Alt+Tab away: the last position inside stays "the mouse". A control touched on the way out stays hovered (the star panel is 16 px from the corner), the hovered object keeps its outline, and the wanderer keeps running from that point, so near its path it loops "Run away" and "Too tired" until the mouse comes back. (`platforms/window_events.cpp:253-255`, `platforms/window_input.cpp:140-151`, `code/game/demo.cpp:324`, `code/game/selection.cpp:41-46`, `code/game/yard.cpp:75-85`) | Call `TrackMouseEvent(TME_LEAVE)` on the first move, and clear the position on `WM_MOUSELEAVE` and in `release_all()`. `Demo::mouse_ray` already handles "no mouse position". |
| `F-WIN-04` | Nothing is drawn while the title bar is dragged or the window is resized: `DefWindowProcW` runs its own modal loop, and the game's loop waits. The scene no longer jumps afterwards, since a frame moves it on by at most 0.1 s, but nothing moves during the drag. And when the window is enlarged, the new area is never painted (no background brush, no redraw), so it shows stale or stretched pixels until the button is released. (`platforms/window_events.cpp:39-44`, `:261-262`, `platforms/window.cpp:13-23`) | On `WM_ENTERSIZEMOVE` start a timer and draw a frame from `WM_TIMER` through a callback; stop it on `WM_EXITSIZEMOVE`. |
| `F-WIN-05` | Only one `Window` can exist, and bad sizes aren't rejected. The window class is registered and unregistered per `Window`, so a second one throws "Failed to register window class", and destroying the first unregisters the class under the second. `fit_to_monitor` can throw after `CreateWindowExW`, leaking the window and the class. A width or height of 0 or less gives an infinite or NaN scale, and a float-to-int cast that is undefined. (`platforms/window.cpp:25-28`, `:40`, `:43-47`, `:189-194`) | Register the class once, and throw for sizes of 0 or less before creating the window. |
| `F-WIN-06` | There is no request for the dedicated GPU. On laptops with NVIDIA Optimus or AMD switchable graphics, the process starts on the integrated GPU unless the exe exports `NvOptimusEnablement` and `AmdPowerXpressRequestHighPerformance`. Not tested on such hardware. (nothing in `code/`) | Export both variables from `main.cpp`. |

## 6. OpenGL layer, graphics module and shaders

| ID | Problem | Fix |
| --- | --- | --- |
| `F-GL-02` | **Confirmed by building.** The module's PCH header doesn't cover what the module uses, so the module doesn't compile on its own. `core/headers.hpp` has `<cassert>`, `<cstdint>`, `<format>`, `<utility>` and `<windows.h>`, but `buffer.hpp` uses `std::span` and `std::byte`, and `functions.hpp` uses `std::runtime_error` and `std::is_pointer_v`. A file with only the module's PCH and its headers fails with `'span': is not a member of 'std'`. It builds today because the engine's own PCH is precompiled into the same target. The module also relies on the engine to define `NOMINMAX` and `WIN32_LEAN_AND_MEAN` for its `<windows.h>`. (`modules/graphics/core/headers.hpp:3-8`, `graphics/opengl/buffer.hpp:23`, `:28`, `functions.hpp:12-13`, `:59`) | Add `<span>`, `<cstddef>`, `<stdexcept>` and `<type_traits>`, and put the two definitions on the module's INTERFACE target. |
| `F-GL-03` | `Object::destroy()` is `const`, so it can't clear `_handle`, which keeps the dead name. A second `destroy()`, or `destroy(); create();` where the create fails (the pattern in `QuadBatch::reserve()`, which both batched renderers use), later deletes whichever object the driver gave that name to next. `handle()` also keeps returning the dead name. This keeps the explicit create and destroy design. No double destroy exists in the code today. (`modules/graphics/graphics/opengl/object.hpp:14`, `:25`, `buffer.hpp:18-21`, `vertex_array.hpp:20-23`, `quad_batch.hpp:119-126`) | Make `destroy()` non-const, and set `_handle = 0` after the delete. |
| `F-GL-04` | Two typed enums can't express values the callers need, so the callers cast. Storage that is never updated is written `buffer_storage { }`, which is 0 and not an enumerator. Clearing colour and depth together is a `static_cast` of two `to_underlying` values. (`graphics/opengl/buffer_enums.hpp:12-15`, `commands_enums.hpp:13-18`, `mesh.cpp:13`, `:16`, `quad_batch.hpp:126`, `code/game/yard.cpp:94`) | Add a named enumerator for 0, and an `operator|` for the two flag enums. |
| `F-GL-05` | `Framebuffer::blit`'s colours depend on whichever `PipelineState` was applied last. Since OpenGL 4.4, a blit converts between linear and sRGB only while `GL_FRAMEBUFFER_SRGB` is enabled. Blitting a linear scene to the sRGB window after a pipeline with `srgb_framebuffer = false` copies the raw values, and the picture comes out dark. Neither blit function sets or documents it. Not hit today: the game never blits. (`framebuffer.cpp:241-262`, `pipeline_state.cpp:32-39`) | Enable `GL_FRAMEBUFFER_SRGB` around the blit, or take it as a parameter, and say so in the header. |
| `F-GL-06` | `Texture` and `Renderbuffer` don't check the driver's limits. A size above `GL_MAX_TEXTURE_SIZE`, or a sample count above `GL_MAX_SAMPLES`, makes the storage call fail with a GL error that nothing reports outside Debug. The atlas then draws black, or the framebuffer reports only "an attachment is incomplete". The font atlas can now ask for up to 8192 x 8192. (`texture.cpp:43-53`, `renderbuffer.cpp:12-20`) | Query the two limits once, and throw with the numbers, as the constructors already do for sizes of 0 or less. |
| `F-GL-08` | The shadow lookups use `texture()` inside non-uniform control flow: after an early return, in a loop, and behind `diffuse_amount > 0.0 ? ... : 0.0`. GLSL leaves the implicit derivatives undefined there. It is harmless only while the shadow map has one level; give it mipmaps (`Texture`'s default, `M-GL-05`) and the shadow gets seams along the N.L = 0 line. (`shaders/blinn_phong.frag:34-37`, `:50`, `:84`) | Use `textureLod(shadow_map, ..., 0.0)`. |

## 7. File formats and decoders

| ID | Problem | Fix |
| --- | --- | --- |
| `F-FMT-04` | A cut-off sprite atlas text file is accepted as a good cache. The `.txt` has its fingerprint at the top, and no sprite count or end line, and `load` never compares the names with the sources it has just listed. A file that ends part-way through the sprite lines, after a crash or a full disk, passes every check; `find("ui/heart")` then throws on every start until the cache is deleted. The write side makes it reachable: `SpriteAtlas::save` and `PngFile::write` write in place and test the stream before it is flushed. The camera timeline already writes through `platform::FileReplacer`. The font atlas is safe: its text sits inside the PNG, with a checksum. (`sprite_atlas.cpp:316-360`, `:380-387`, `png_file.cpp:834-848`) | Write a sprite count, or compare the cached names with the sources, and write both files through `platform::FileReplacer`. |
| `F-FMT-07` | `Tr` after `d` in an MTL can make a model invisible. The last of the two wins. Some exporters write both with the same meaning, such as `d 1.0` then `Tr 1.0`, which gives an opacity of 1 - 1 = 0. Other loaders let `d` win for this reason. Not tested with such a file. (`mtl_file.cpp:60-67`) | Once a material has a `d`, ignore `Tr`. |
| `F-FMT-09` | A WAV whose `data` size is larger than the file is rejected as "cut off". Tools that write a WAV to a pipe can't go back to fill in the size, and leave it at `0xFFFFFFFF`; a truncated download has the same shape. Most players use the data up to the end of the file. (`wav_file.cpp:70-73`) | Clamp the `data` chunk to the file, and keep the error for other chunks. |
| `F-FMT-10` | **Confirmed by running.** `Zlib::compress` makes data that doesn't compress 5% larger: 200,000 random bytes became 210,877. It writes one fixed-Huffman block and never falls back to a stored block, so noisy sprites make cache PNGs larger than their raw pixels. The output is always valid. (`zlib.cpp:533-565`) | Write a stored block when the fixed-code output would be larger than the input. |
| `F-FMT-11` | Every start reads and hashes every source PNG, even when the cache is then used. `find_sources` loads each file whole, hashes it one byte at a time, and keeps all the files in memory until the load ends. The cost grows with the sprite folder, and Debug pays it with checked iterators. Not timed. (`sprite_atlas.cpp:243-288`, `fingerprint.cpp:3-9`) | Fingerprint the names, sizes and modification times, and hash contents only when those differ. |
| `F-FMT-12` | **Confirmed by running.** `CameraTimeline::record` fails for a file name with no folder: `create_directories("")` throws "The system cannot find the path specified". `FontAtlas::save`, `SpriteAtlas::save` and `SettingsFile::save` all guard it with `has_parent_path()`. Today's caller passes a full path. (`camera_timeline.cpp:224`) | Add the same guard. |
| `F-FMT-13` | `RectanglePacker::rectangle` has its four data members before its functions, against the member-order rule. It is the only type in this area that does. (`rectangle_packer.hpp:12-24`) | Move the members below the functions. |

## 8. UI, text and sprites

| ID | Problem | Fix |
| --- | --- | --- |
| `F-UI-03` | Only `\n` is handled in a text layout. Every other control character goes to `glyph_for`, and the atlas holds 32 to 255, so `\t` and `\r` are drawn as the missing glyph. A label with `"a\tb"`, or text read from a file with Windows line endings, shows a box at each tab and at the end of each line. (`text_layout.cpp:54-80`) | Skip `\r`, and give `\t` an advance without a quad. |
| `F-UI-04` | Centred and right-aligned labels move the whole block; every line still starts at the block's left edge. A two-line centred label has its shorter line flush left under the longer one, although the class says it shows "one line or more". (`label.cpp:21-30`, `text_layout.cpp:56-61`) | Keep each line's width in `TextLayout`, and offset each line. |
| `F-UI-05` | A text field given starting text, or `set_text` before it is arranged, scrolls with a width of 0: `text_space()` is minus twice the padding, so the first visible character moves up to the caret and the visible text is laid out empty. The next `update()` repairs it, so it shows only if the field is drawn before its first update; an unfocused field with long text then shows its end, not its start. (`text_field.cpp:16`, `:138-141`, `:299-310`) | Don't scroll while `text_space() <= 0`, and scroll to the start when the field doesn't have the keyboard. |
| `F-UI-06` | A `caret_blink` of 0, the natural way to ask for a caret that doesn't blink, hides the caret for good: the wrap is skipped, and `m_since_caret_moved < caret_blink` is `0 < 0`. (`text_field.cpp:33-40`, `:93`) | Always show the caret when `caret_blink <= 0`. |

## 9. Mathematics and behaviour trees

| ID | Problem | Fix |
| --- | --- | --- |
| `F-CORE-03` | Maths that nothing tests. `mat4::inverse()` and `mat4::transpose()` have no caller in `code/`, and are kept on purpose, marked `[[maybe_unused]]`, but nothing checks them either. `inverse()`'s promise that "a small object still inverts" holds only down to a scale of about 1e-13, because the cofactors underflow (run: 1e-13 inverts, 1e-16 returns nothing). In the mathematics module, `core/functions.hpp` is an empty namespace and `core::vec4` is unused. (`mathematics/mat4.cpp:164-238`, `modules/mathematics/core/functions.hpp`, `core/vec4.hpp`) | Cover `inverse()` and `transpose()` with a test (`M-BLD-17`), and say how small an object still inverts. Delete the module's empty `functions.hpp` and `vec4` until needed. |

---

## What is solid

Each of these was checked, and found correct.

- **Lifetimes and order in `Game`.** `m_window_manager` comes before every OpenGL member, so every OpenGL object is destroyed while the context is alive, on a normal exit, on the early return, and during unwinding. `main`'s `catch` runs after the `Game` is gone, so the error box is never hidden behind a fullscreen window. `Scene` keeps its objects in a `std::deque`, so the pointers `Selection` and the wanderer hold stay valid.
- **The frame's OpenGL state.** Each of the five `PipelineState`s sets all five states, so nothing leaks between passes. The depth mask is on at all three clears, the viewport is restored after the shadow pass, and the shadow texture is never sampled while it is the target.
- **Uniform blocks.** All seven blocks match their GLSL declarations member by member under std140, in all 12 shaders. Binding points and texture units come only from `ShaderBindings`, and are unique.
- **Shadow maths.** The light's projection, the shader's lookup, the compare sampler, the depth bias and the normal offset are consistent with each other.
- **The module's OpenGL constants.** All match the registry, so the "TODO verify" comment in `constants.hpp` can go.
- **Window input.** Alt alone, F10 and Alt+letter are stopped while Alt+F4 and Alt+Space still work. Focus loss releases keys and buttons. Key repeat isn't a press, so holding F11 doesn't flicker. A minimised window keeps its last real size, so no aspect ratio or clamp ever sees 0.
- **The decoders, on valid files.** PNG, zlib in both directions, TrueType, WAV and the rasterizer passed every comparison in "How it was checked". The Vorbis decoder was read against the Vorbis I text again: codeword lengths, floor 1, the three residue layouts, coupling and the window. `music.ogg` decodes to 8,096,256 frames.
- **The cache loaders.** Both compare a size with the room left after the corner, so `x + width` can't overflow. The font atlas text is protected by a checksum.
- **The controls.** A press and release in one frame is one click in `Clickable`. A button held since before the mouse came over a control never hovers it. A drag that starts on a panel can't move the camera. One Escape only takes the keyboard from the text field; it doesn't also open the menu. The text field's limit counts characters, not bytes, and both of its scroll loops end for a zero width.
- **The batched renderers.** They grow before they upload, nothing is dropped, and no index wraps.
- **Timelines.** `Timeline` can't divide by a zero-length segment, and a closed smooth loop is continuous in value and slope through the wrap.
- **Particles.** The terminal speed is gravity over drag at any frame time. Landing compares heights after the move, so a long frame can't pass through the floor.
- **Behaviour trees.** Status, aborts and restarts are right in every composite and decorator tested. Blackboard pointers survive a set of the same type.
- **Maths.** `perspective` matches the default OpenGL clip range. The rotations are right-handed. `look_at` puts the target on -z. `m * m.inverse()` is the identity to 2.4e-7. The slab test handles zero direction components without dividing. All generated meshes wind counter-clockwise from outside.
- **Audio threading.** Everything the game and audio threads share is touched only under the mutex. Voices hold shared ownership of their samples, so destroying a `Sound` while it plays is safe. The audio thread is joined before its COM objects are released. Positions and ids can't overflow over long play times.
- **The project's rules.** No default argument anywhere in the engine, the game or the modules. Apart from the rows above, data members come last and vectors are given values.
