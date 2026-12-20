# Code review by Fable: `0.0.1`

This review covers the `0.0.1` branch at `1cfaf76` ("Fix review items in the engine's file formats and UI"): the build files, `code/main.cpp`, `code/game`, `code/game_engine`, the shaders, and the graphics and mathematics modules. It comes after `REVIEW_MAC.md` and a Windows review, whose items have all since been fixed, and it lists only what those two don't: none of their open items is repeated here. Like them, it lists **improvements to the existing code only**.

Line numbers refer to `1cfaf76`.

Every finding has an ID: `F`, then the area, then a number. Findings from `REVIEW_MAC.md` keep their `M-` IDs, and section 1 says where that review no longer matches the code.

| Area | Code |
| --- | --- |
| Project, build and modules | `BLD` |
| OpenGL layer, graphics module and shaders | `GL` |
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
| Wanderer | The real `wanderer.cpp`, driven without a window: it patrols normally from the front, and got stuck behind the house. Since fixed. |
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

- **The modules.** The graphics module depends on the engine for its standard headers, which it shouldn't (`F-GL-02`).
- **Project rules.** The rules hold. No default argument was found anywhere, and the one type with its members out of order has since been fixed.

Many of the low rows can't be reached from the game today; each row says so where that is the case.

---

## 1. Where `REVIEW_MAC.md` no longer matches the code

The open items of `REVIEW_MAC.md` were checked against `1cfaf76`. None of them is fully fixed. These need a correction:

| ID | Today |
| --- | --- |
| `M-BLD-09` | Partly out of date: `modules/graphics/graphics/opengl` now holds 17 headers. Only `graphics/vulkan` and the platforms folders are empty. |
| `M-BLD-10` | Partly out of date: the mathematics module now has `vec2`, `vec4` and `pi` beside `rgb`. The split remains, and the engine now mixes `core::vec2` with `math::vec3`. |
| `M-GL-09`, `M-GL-13` | The counts changed: `Buffer` and `VertexArray` are now the module's `Object`s. Six `OpenGLObject` wrappers remain. |

The other open items still stand as written, at new line numbers. The ones looked up: `M-GL-04` the module's `buffer.hpp:23-31`; `M-BLD-15` `code/CMakeLists.txt:33`.

---

## 2. Project, build and modules

| ID | Problem | Fix |
| --- | --- | --- |
| `F-BLD-02` | The asset copy only adds and updates files, so one deleted or renamed in the repository stays next to the executable. `build/code/Debug/shaders` still has `outline.vert` and `outline.frag`, which are gone from `shaders/`. For sprites it matters: `SpriteAtlas` packs every `.png` under `sprites/`, so a removed or renamed sprite stays in the atlas, and "file missing" bugs hide until a clean build. (`code/CMakeLists.txt:36-44`) | Mirror the folders instead of copying into them, for example with a small Python sync script run by the target. |
| `F-BLD-03` | The sources are UTF-8 without a BOM, and MSVC isn't told so (no `/utf-8`). The one non-ASCII literal, `" » "` in `Wanderer::activity`, only reaches the binary intact because the build machine's code page happens to pass the bytes through. On another code page it changes or warns (C4819). (`code/CMakeLists.txt:25-26`, `code/game/wanderer.cpp:335`, `:352`) | Add `/utf-8` to the MSVC options. |
| `F-BLD-04` | Every module puts its own root on the include path, and each has a top-level `core/` folder, so all modules share one `core/...` include namespace. `core/headers.hpp` already exists twice (graphics and mathematics). The first time two modules have a file of the same name under `core/`, `#include "core/x.hpp"` silently takes whichever module comes first. The engine's own `platforms/` and `mathematics/` folders will collide with `modules/platforms/platforms/` the same way. (`modules/graphics/core/CMakeLists.txt:2`, `modules/mathematics/core/CMakeLists.txt:2`, `code/game_engine/CMakeLists.txt:7`) | Give each module a unique first path component and namespace, such as `mathematics/...` and `mathematics::`. |
| `F-BLD-05` | The modules are separate repositories, but none can be configured or checked on its own: no `cmake_minimum_required`, no `cxx_std_23` on the INTERFACE targets, and no translation unit. A module header is only ever compiled through the engine files that happen to include it, so `core/vec4.hpp` and `core/functions.hpp` are compiled only if something uses them. (`modules/graphics/CMakeLists.txt:1`, `modules/mathematics/CMakeLists.txt:1`) | Add to each module a small check target that compiles one `.cpp` including every header, plus `cmake_minimum_required` and `target_compile_features(... INTERFACE cxx_std_23)`. |

## 3. OpenGL layer, graphics module and shaders

| ID | Problem | Fix |
| --- | --- | --- |
| `F-GL-02` | **Confirmed by building.** The module's PCH header doesn't cover what the module uses, so the module doesn't compile on its own. `core/headers.hpp` has `<cassert>`, `<cstdint>`, `<format>`, `<utility>` and `<windows.h>`, but `buffer.hpp` uses `std::span` and `std::byte`, and `functions.hpp` uses `std::runtime_error` and `std::is_pointer_v`. A file with only the module's PCH and its headers fails with `'span': is not a member of 'std'`. It builds today because the engine's own PCH is precompiled into the same target. The module also relies on the engine to define `NOMINMAX` and `WIN32_LEAN_AND_MEAN` for its `<windows.h>`. (`modules/graphics/core/headers.hpp:3-8`, `graphics/opengl/buffer.hpp:23`, `:28`, `functions.hpp:12-13`, `:59`) | Add `<span>`, `<cstddef>`, `<stdexcept>` and `<type_traits>`, and put the two definitions on the module's INTERFACE target. |
| `F-GL-03` | `Object::destroy()` is `const`, so it can't clear `_handle`, which keeps the dead name. A second `destroy()`, or `destroy(); create();` where the create fails (the pattern in `QuadBatch::reserve()`, which both batched renderers use), later deletes whichever object the driver gave that name to next. `handle()` also keeps returning the dead name. This keeps the explicit create and destroy design. No double destroy exists in the code today. (`modules/graphics/graphics/opengl/object.hpp:14`, `:25`, `buffer.hpp:18-21`, `vertex_array.hpp:20-23`, `quad_batch.hpp:180-187`) | Make `destroy()` non-const, and set `_handle = 0` after the delete. |
| `F-GL-04` | Two typed enums can't express values the callers need, so the callers cast. Storage that is never updated is written `buffer_storage { }`, which is 0 and not an enumerator. Clearing colour and depth together is a `static_cast` of two `to_underlying` values. (`graphics/opengl/buffer_enums.hpp:12-15`, `commands_enums.hpp:13-18`, `mesh.cpp:13`, `:16`, `quad_batch.hpp:187`, `code/game/yard.cpp:94`) | Add a named enumerator for 0, and an `operator|` for the two flag enums. |
| `F-GL-05` | `Framebuffer::blit`'s colours depend on whichever `PipelineState` was applied last. Since OpenGL 4.4, a blit converts between linear and sRGB only while `GL_FRAMEBUFFER_SRGB` is enabled. Blitting a linear scene to the sRGB window after a pipeline with `srgb_framebuffer = false` copies the raw values, and the picture comes out dark. Neither blit function sets or documents it. Not hit today: the game never blits. (`framebuffer.cpp:241-262`, `pipeline_state.cpp:32-39`) | Enable `GL_FRAMEBUFFER_SRGB` around the blit, or take it as a parameter, and say so in the header. |
| `F-GL-06` | `Texture` and `Renderbuffer` don't check the driver's limits. A size above `GL_MAX_TEXTURE_SIZE`, or a sample count above `GL_MAX_SAMPLES`, makes the storage call fail with a GL error that nothing reports outside Debug. The atlas then draws black, or the framebuffer reports only "an attachment is incomplete". The font atlas can now ask for up to 8192 x 8192. (`texture.cpp:43-53`, `renderbuffer.cpp:12-20`) | Query the two limits once, and throw with the numbers, as the constructors already do for sizes of 0 or less. |
| `F-GL-08` | The shadow lookups use `texture()` inside non-uniform control flow: after an early return, in a loop, and behind `diffuse_amount > 0.0 ? ... : 0.0`. GLSL leaves the implicit derivatives undefined there. It is harmless only while the shadow map has one level; give it mipmaps (`Texture`'s default, `M-GL-05`) and the shadow gets seams along the N.L = 0 line. (`shaders/blinn_phong.frag:34-37`, `:50`, `:84`) | Use `textureLod(shadow_map, ..., 0.0)`. |

## 4. Mathematics and behaviour trees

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
- **The project's rules.** No default argument anywhere in the engine, the game or the modules. Data members come last and vectors are given values.
