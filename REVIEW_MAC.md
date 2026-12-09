# Code review: `0.0.1`

This review covers the `0.0.1` branch at `fc43f94` ("Add a showcase mode that flies the camera along a timeline") and its five submodules. It lists **improvements to the existing code only**. It proposes no new features.

Line numbers refer to that commit. The code is Win32-only, so it was read rather than built on Windows. The platform-independent parts, such as the decoders and the rasterizer, were compiled with `clang++ -std=c++2b -Wall -Wextra -Wpedantic`. Two of the findings below were confirmed by running them: the rasterizer underflow and the UTF-8 decoding.

Every finding has an ID: `M` for this Mac review, then the area, then a number. For example, `M-GL-01` is the first finding in "Platform and OpenGL layer". `REVIEW_WIN.md` refers to these IDs when it reports what has changed.

| Area | Code |
| --- | --- |
| Project, build and submodules | `BLD` |
| Application loop | `LOOP` |
| Platform and OpenGL layer | `GL` |
| File formats, decoders and rasterizer | `FMT` |
| UI, text, sprites and animation | `UI` |
| Behaviour tree, maths, camera, gizmo and scene | `CORE` |

## Overall

The code is careful and well commented:

- The RAII OpenGL wrappers clean up properly, even when a constructor throws.
- The std140 block sizes match the GLSL.
- The zlib, PNG and TTF decoders are correct on well-formed input, including the Paeth filter, Adam7 interlacing, sub-byte bit depths and the CRC and Adler checks.
- The behaviour tree resets and aborts its children correctly.
- The text field edits a `std::u32string`, which avoids the usual mix-up between bytes and code points.

Most of the real problems sit at the edges:

- one committed typo that breaks the build;
- input routing between the UI, the gizmo and the camera;
- unchecked degenerate input, such as NaN or infinite values, zero sizes and hostile files;
- no warnings, no GL error reporting and no tests, so mistakes stay silent.

The main structural debt is the 700-line `main()`, plus code copied between the renderers, the atlases and the UI controls.

## Fix first

| # | IDs | What |
| --- | --- | --- |
| 1 | `M-BLD-01` | The branch doesn't compile. |
| 2 | `M-BLD-03` | Turn on warnings for every target, and keep the build at 0 warnings. |
| 3 | `M-FMT-01`, `M-UI-04` | The out-of-bounds write in the rasterizer and the out-of-bounds read in `Timeline::sample`. |
| 4 | `M-UI-01`, `M-LOOP-01`, `M-LOOP-02` | Input routing: a click fires when focus is lost, a gizmo drag gets stuck over the panel, and the camera zooms and orbits through the panel. |

---

## 1. Project, build and submodules

| ID | Problem | Fix |
| --- | --- | --- |
| `M-BLD-01` | The branch doesn't compile: there is a stray `e` after a closing brace (`    }e`). (`camera_timeline.cpp:219`) | Delete it. |
| `M-BLD-02` | The C++ standard is only set in the preset. Configuring without it falls back to the compiler's default, and `<print>`, `<format>` and `std::ranges::contains` then fail to compile. (`CMakePresets.json`) | Put `target_compile_features(games-framework PRIVATE cxx_std_23)` on the target, and keep the preset for the build folder only. |
| `M-BLD-03` | No warning flags are set, which is why slips such as the unused parameter in `Texture::destroy` (`texture.cpp:126`) compile quietly. (`code/CMakeLists.txt`) | Turn on `/W4` or `-Wall -Wextra -Wpedantic` for every target, and keep the build at 0 warnings. |
| `M-BLD-04` | The project is Windows-only, but CMake doesn't say so. `target_link_libraries(... user32 gdi32 opengl32 ...)` is unconditional, so a configure on macOS or Linux fails at link time with an unclear error. (`code/CMakeLists.txt`) | Guard it with `if(WIN32)`, or fail early with `message(FATAL_ERROR ...)`. |
| `M-BLD-05` | The executable is a console program: `add_executable` has no `WIN32` flag, so a console window always opens next to the game. (`code/CMakeLists.txt`) | If that is intended, add a comment saying so. |
| `M-BLD-06` | Most submodule commits reuse the parent repository's messages. For example, `physics-module`'s "Update the house model with a road, flower beds and grass" only adds an empty `CMakeLists.txt`, so their history is meaningless. (submodules) | Give the submodule commits their own messages. |
| `M-BLD-07` | No branch is named for any submodule, so `git submodule update --remote` follows each one's `main`, not `0.0.1`. Clones still check out the pinned commits. (`.gitmodules`) | If they should track `0.0.1`, run `git submodule set-branch --branch 0.0.1 <path>`. |
| `M-BLD-08` | It adds `platforms`, `graphics` and `mathematics` but not `physics` or `resources`. `resources` has no `CMakeLists.txt` at all. (`modules/CMakeLists.txt`) | Add them, or say why they are left out. |
| `M-BLD-09` | Empty scaffolding: `graphics/core`, `graphics/opengl`, `graphics/vulkan`, `platforms/core` and `platforms/{windows,macos,linux}` are empty, while the real platform and graphics code lives in `code/`. The layout suggests a structure the code doesn't have. (`modules/`) | Move the code into its modules, or drop the empty folders until they hold something. |
| `M-BLD-10` | The maths is split in two: the module holds only `core::rgb`, while `vec2`, `vec3`, `mat4`, `aabb` and `ray` live under `math::` in `code/`. (`mathematics-module`, `code/mathematics`) | Put them together under one namespace. |
| `M-BLD-11` | `core::rgb` has no default member initialisers (unlike `vec2` and `vec3`), so `core::rgb c;` is uninitialised. (`mathematics-module`) | Add `{ }` initialisers. |
| `M-BLD-12` | Namespaces are inconsistent: `behaviour::`, `math::` and `platform::` exist, but every other class sits in the global namespace. (everywhere) | Pick one framework namespace. |
| `M-BLD-13` | The precompiled header holds every std header, and no source file includes what it uses. Each header should still compile on its own, which matters once code moves into the submodules. (`code/headers.hpp`) | Keep the PCH, but add the real includes. |
| `M-BLD-14` | Stray leading spaces on several lines, for example `          cmake_minimum_required`. (`CMakeLists.txt`, `code/CMakeLists.txt`, `modules/mathematics/*/CMakeLists.txt`) | Remove them. |
| `M-BLD-15` | `SOURCE_DIRECTORY` is compiled into the binary, so the recording feature writes into the source tree of whichever machine built it. (`code/CMakeLists.txt:15`, `main.cpp:377`) | Guard it, for example Debug only or a CMake option. |
| `M-BLD-16` | The README is a single heading. (`README.md`) | Describe how to build and run, the `--showcase` flag and the module layout. |
| `M-BLD-17` | No tests. The behaviour tree is compiled in but used nowhere. The maths, decoders, UTF-8 code and timeline are pure, testable code, and tests would have caught several bugs below. (build) | Add an `add_test` target. |

## 2. Application loop (`main.cpp`)

| ID | Problem | Fix |
| --- | --- | --- |
| `M-LOOP-01` | A gizmo drag gets stuck over the panel. `gizmo.update()` is skipped whenever `star_panel.has_mouse()`, including during a drag. Releasing over the panel leaves `m_drag` set, so the handle stays highlighted, and the next press continues the old drag and the object jumps to the mouse. (`main.cpp:598`) | Always update the gizmo while it has a drag; let the panel block only hover and the start of a drag. |
| `M-LOOP-02` | The camera ignores the UI. `camera_controller.update` runs before the UI and regardless of it, so the wheel over the panel zooms and a middle-drag starting on it orbits. The comment "The interface gets the mouse first" is only true for selection. (`main.cpp:486`, `:524`) | Skip the controller when the panel has the mouse. |
| `M-LOOP-03` | The splash viewport is never set. Only `Framebuffer::bind()` and `bind_window()` call `glViewport`, and the splash calls neither, so after a resize during the splash it draws into the old-size rectangle. (`main.cpp:106-130`, `466-477`) | Set the viewport in `draw_splash`. |
| `M-LOOP-04` | The frame delta is never clamped. Dragging or resizing the window runs a modal loop inside `DispatchMessageW`, so one frame can last seconds: a looping showcase jumps, and a non-looping one ends the app. (`main.cpp:501`, `:515`) | Clamp it, for example `std::min(frame_seconds, 0.1f)`. |
| `M-LOOP-05` | Total time is accumulated in `float`. After about 3 days a float step is 0.03 s, so 16 ms frames round to 0 or 0.03, and `Wait`, `Timeout` and `Cooldown` misbehave. (`main.cpp:508`, `behaviour/tree.cpp:17`) | Use `double` seconds, and wrap the showcase time modulo `end()` when it loops. |
| `M-LOOP-06` | The loop busy-spins while minimised. `SIZE_MINIMIZED` is ignored and rendering continues with no swap interval. On many drivers `SwapBuffers` returns immediately when minimised, so one core stays at 100%. (`window_events.cpp:106`) | When `IsIconic`, wait on messages (`WaitMessage`). |
| `M-LOOP-07` | `main()` is one 700-line function. (`main.cpp:61-761`) | Cut out `load_program` (`:94-150`), `build_star_panel` (`:224-315`), `handle_star_panel_events` (`:550-584`), `update_selection_and_gizmo` (`:586-620`), `render_scene` (`:622-665`) and `render_overlay` (`:667-743`). Gather the loose demo state (`:214-222`) into one struct. |
| `M-LOOP-08` | Repeated setup: the stage/stage/program triple is written out six times; `executable_directory()` (a `GetModuleFileNameW` call) runs eight times; ten `ShaderStage` objects live for the whole run although they are detached after linking. (`main.cpp`) | Write a helper, compute the directory once, and drop the stages after linking. |
| `M-LOOP-09` | The loop reads its inputs piecemeal. An `input` alias appears halfway (`:498`) while earlier lines call `window_manager.input()`, and `steady_clock::now()` is read three times per frame. (`main.cpp:491-500`) | Take one `input` and one `now` at the top of the iteration. |
| `M-LOOP-10` | Work that only needs to happen on change runs every frame: `arrange_star_panel()` twice, `scene.bounds()` and `shadow_map.fit`, and formatting the status string. (`main.cpp`) | Do each only when its inputs change. |

## 3. Platform and OpenGL layer

| ID | Problem | Fix |
| --- | --- | --- |
| `M-GL-01` | Alt and F10 freeze the game. `WM_SYSKEYDOWN`/`WM_SYSKEYUP` go to `DefWindowProcW` and `WM_SYSCOMMAND` isn't handled, so tapping Alt or F10 sends `SC_KEYMENU` and enters the modal menu loop until the next input. Alt+letter sends an unhandled `WM_SYSCHAR`, which beeps. (`platforms/window_events.cpp:131-137`) | Return 0 for `WM_SYSCOMMAND` with `SC_KEYMENU`, and swallow `WM_SYSCHAR`. Alt+F4 keeps working through `WM_SYSKEYDOWN`. |
| `M-GL-02` | A missing `.mtl` file fails the whole model, although the header says parts with an unknown material use the default material: `TextFile` throws for a missing `mtllib`. (`model.cpp:25-30`, `model.hpp:8-10`) | Catch per library and fall back to the defaults, or fix the comment. |
| `M-GL-03` | No GL error reporting: no `glGetError`, no `KHR_debug`, no debug context. Every GL mistake is silent, such as `Buffer::update` on a static buffer, too many MSAA samples or a zero-size buffer. (OpenGL layer) | In Debug, create the context with `WGL_CONTEXT_DEBUG_BIT_ARB` and install `glDebugMessageCallback`. |
| `M-GL-04` | Buffers aren't validated. Size 0 is `GL_INVALID_VALUE` and leaves the buffer without storage; `update()` checks neither `offset + size` nor that the buffer is dynamic. (`buffer.cpp:6`) | Throw on empty data, and store the size and flags. |
| `M-GL-05` | `Texture` defaults to mipmaps, even for empty render targets. Only level 0 is drawn into, so minified reads sample undefined levels. `ShadowMap` only avoids it by opting out. (`texture.hpp:50`) | Default to no mipmaps for the empty-texture constructor. |
| `M-GL-06` | The std140 mirrors are checked only by `sizeof`, so swapping two same-sized fields compiles and silently breaks lighting. The current layouts are correct (Camera 144, Light 112, Material 32 bytes). (`renderer.hpp:83-86`) | Add `offsetof` `static_assert`s, and assert `std::is_trivially_copyable_v` in `UniformBuffer`. |
| `M-GL-07` | The window isn't DPI-aware: no manifest, no `SetProcessDpiAwarenessContext`, and `AdjustWindowRect` is DPI-unaware. At 125% or 150% the GL output is stretched and blurry, and the 1920×1080 client area is larger than a 1080p screen. (`window.cpp:29-30`) | Declare per-monitor v2 awareness and use the DPI-aware functions. |
| `M-GL-08` | `WM_CAPTURECHANGED` isn't handled. If another window takes the capture without a focus change, the button-up never arrives and an orbit drag sticks. (`window_events.cpp:74-90`) | Clear the mouse buttons on `WM_CAPTURECHANGED`. |
| `M-GL-09` | Creation checks are inconsistent: six wrappers throw when `id() == 0`, but `Buffer` and `VertexArray` don't. (GL wrappers) | Check once, in the `OpenGLObject` constructor. |
| `M-GL-10` | Per-object uniforms are uploaded for every draw: two `glNamedBufferSubData` calls into the same UBOs, with the scene drawn twice per frame, which makes the driver stall or version the buffers. The shadow pass also uploads the material, which `shadow_depth.*` never reads. (`renderer.cpp:36-44`) | Write all per-object blocks once per frame into one UBO and select each with `glBindBufferRange`, or at least skip the material in the depth pass. |
| `M-GL-11` | The normal matrix, `transpose(inverse(mat3(model)))`, is computed per vertex. (`blinn_phong.vert:26`) | Compute it once per object on the CPU and pass it in the model block. |
| `M-GL-12` | The GL wrappers can't be moved: copy is deleted, no move is declared, and the reference member rules out assignment. This is why `model.hpp:31` needs a `std::deque<part>`. (`opengl_object.hpp:16-18`, `:46`) | Store a pointer, and add moves that zero the source id. |
| `M-GL-13` | `create()` and `destroy()` are written out nine times. (9 wrapper classes) | A small policy (two function-pointer template parameters) would remove about 100 lines. |
| `M-GL-14` | `Texture::destroy` ignores its `opengl` parameter and calls the GL 1.1 `glDeleteTextures` directly. (`texture.cpp:126-129`) | Go through the function table like the other wrappers. |
| `M-GL-15` | Binding points and texture units are scattered, kept in sync only by comments, and hard-coded again in GLSL. `UniformBuffer` binds at construction, so a second instance on the same binding silently steals it. (`renderer.cpp`, `text_renderer.cpp`, `sprite_renderer.cpp`, `splash_screen.cpp`, `main.cpp`) | Put them all in one `bindings.hpp`. |
| `M-GL-16` | The blocks are duplicated per shader (`Camera` ×3, `Model` ×3, `Light` ×2, `Material` ×2), and each copy must also match `renderer.hpp`. (GLSL) | `ShaderStage` already passes a count to `glShaderSource`, so prepend a shared `common.glsl`. |
| `M-GL-17` | Each owns a `Texture` plus a `TextureSampler` with an identical `bind(unit)`, and several create identical samplers. (`ShadowMap`, `FontAtlas`, `SpriteAtlas`, `SplashScreen`) | Add a `SampledTexture` type, or share samplers. |
| `M-GL-18` | `RenderbufferFormat` duplicates part of `TextureFormat`, so there are two `kind_of` functions. (`framebuffer.cpp:15-45`) | Use one enum. |
| `M-GL-19` | Methods that change GPU state are marked `const` (`update`, `set`, the setters, `draw`, `begin`), so `const Renderer renderer` (`main.cpp:338`) is mutated every frame. (`Buffer`, `Texture`, `UniformBuffer`, `Renderer`, `ShadowMap`, `SpriteRenderer`) | Drop `const` from them. |
| `M-GL-20` | Dead code: `ShaderProgram::set_uniform` (which also looks the location up by string each call), `Image::flipped_vertically`, and the `get_uniform_location` and `program_uniform_matrix_4fv` loaders. (`shader_program.cpp:40-45`, `image.cpp:36`) | Remove them. |
| `M-GL-21` | The row-order comments say images go in bottom row first, but every caller uploads top row first and compensates in the texture coordinates. (`texture.hpp:59-61`, `image.hpp:17`) | Fix the comments. |

## 4. File formats, decoders and rasterizer

| ID | Problem | Fix |
| --- | --- | --- |
| `M-FMT-01` | The rasterizer can write before its buffer: float error can put a line clamped to x = 0 at index -1 on row 0. Confirmed with ASan (heap-buffer-overflow 4 bytes before the allocation). font-rs has a guard the port dropped. `FontAtlas` pads its boxes, so it doesn't hit this today. (`glyph_rasterizer.cpp:56-81`) | Clamp `left` and `right` to `[0, width-1]`. |
| `M-FMT-02` | `m_differences` is sized in the member initialiser, before the `width <= 0` check, so a negative size throws `length_error` or `bad_alloc` instead of `runtime_error`, which `font_atlas` doesn't catch. (`glyph_rasterizer.cpp:10-18`) | Validate before allocating. |
| `M-FMT-03` | `utf8::decode` accepts overlong forms, surrogates and values above U+10FFFF, although the header promises U+FFFD. `"\xC0\xAF"` decodes to `/`. `encode` rejects the same values, so a round trip changes text silently. (`utf8.cpp:24-63`) | Reject values below the minimum for their length, D800–DFFF, and above 0x10FFFF. |
| `M-FMT-04` | OBJ smooth normals are averaged per `PartBuilder` (object plus material), so a model without `vn` and with two materials gets a hard seam along the material border. (`obj_file.cpp:58-96`, `257`) | Average across the whole object, or document it. |
| `M-FMT-05` | The RGBA buffer is sized from IHDR before the decompressed size is checked. A 100-byte PNG claiming 16384×16384 allocates 1 GiB, then throws. (`png_file.cpp:410-412`) | Compare the expected size first. |
| `M-FMT-06` | Inflate has no output cap, so a zip bomb works, and the `bad_alloc` escapes every `catch (const std::runtime_error&)` in `png_file.cpp` and the atlas cache fallbacks. (`zlib.cpp:252-270`, `692`) | Add a maximum output size (PNG knows it exactly; zTXt can use a sane limit) and reserve it. |
| `M-FMT-07` | Format 12 cmap groups expand one character at a time with no range or overlap check, so a few thousand groups spanning 0..0x10FFFF effectively hang the loader. Format 4 is similar. (`ttf_file.cpp:628-637`, `666-700`) | Reject bad groups, or cap the number of mapped characters. |
| `M-FMT-08` | Composite glyphs are re-parsed recursively for every use, so with a depth limit of 8 a hostile font costs N⁹ work. (`ttf_file.cpp:294-315`, `485`) | Cache outlines, or cap the total number of components. |
| `M-FMT-09` | Every table in the directory is bounds-checked up front, so a truncated table the parser never reads, such as `DSIG`, fails the font. (`ttf_file.cpp:116`) | Bounds-check only the tables that are read. |
| `M-FMT-10` | A short `tRNS` chunk fails a Gray or RGB PNG, although damaged ancillary chunks are skipped everywhere else. (`png_file.cpp:330-336`) | Skip it. |
| `M-FMT-11` | `#` is a comment anywhere on a line, which truncates `usemtl Material#1` and `mtllib my#lib.mtl`. (`line_parser.cpp:20`) | Treat `#` as a comment only at the start of a line or after whitespace. |
| `M-FMT-12` | A UTF-8 BOM isn't stripped. In an OBJ that starts with one, the first `v` is dropped, so every later positive index is off by one. (`line_parser.cpp:10-24`) | Strip the BOM. |
| `M-FMT-13` | `Kd` and `Ks` require exactly three numbers, but MTL allows one (g and b default to r), so `Kd 0.8` fails the file. (`mtl_file.cpp:46-55`, `74-79`) | Accept one value. |
| `M-FMT-14` | Stored blocks are copied one byte at a time through `read_bits(8)`; the output isn't reserved; the fixed Huffman tables are rebuilt for every fixed block. (`zlib.cpp:286-289`, `293-306`) | Copy stored blocks in bulk, reserve, and build the fixed tables once. |
| `M-FMT-15` | The file goes through `istreambuf_iterator`, then is copied again into `vector<byte>`. (`binary_file.cpp:13-21`) | Size the buffer first and do one `read`. Share the helper with `TextFile`. |
| `M-FMT-16` | `filtered` grows one byte at a time without a `reserve`, although its final size is known. (`png_file.cpp:686-736`) | Reserve it. |
| `M-FMT-17` | `glyph::minimum` and `maximum` are never read (the atlas recomputes them), and they are why each glyph header is parsed twice. (`ttf_file.hpp`, `font_atlas.cpp:445`) | Remove them, or use them. |
| `M-FMT-18` | The comment about single-control-point contours is wrong, and the `first_on_curve == end` branch can't be reached. (`ttf_file.cpp:524-531`) | Fix the comment and drop the branch. |
| `M-FMT-19` | A component with a negative-determinant transform reverses its winding, contrary to the header's promise. (`ttf_file.cpp:485-492`) | Reverse its points. |
| `M-FMT-20` | The "no IHDR" check can't be reached, and a duplicate IHDR is reported as "isn't the first one". (`png_file.cpp:393-396`, `213-215`) | Remove the check and fix the message. |
| `M-FMT-21` | `material_libraries()` copies a vector that is then copied again. (`obj_file.cpp:209-212`, `348-349`) | Move it. |

## 5. UI, text, sprites and animation

| ID | Problem | Fix |
| --- | --- | --- |
| `M-UI-01` | Losing focus fires a click. `WM_KILLFOCUS` calls `release_all()`, so the held button looks released while the mouse is over it. Pressing a button then Alt+Tab activates it. (`clickable.cpp:20-24`) | Cancel the held state instead of clicking. |
| `M-UI-02` | `TextField::has_mouse()` drops out while the button is held: its `mouse_free` test has no "held" term, unlike `Clickable`. From the second frame of holding, hover picking and the gizmo run underneath the field. (`text_field.cpp:34-38`) | Add the held term (see `M-UI-12`). |
| `M-UI-03` | `sprites_per_draw = 0` creates a zero-size buffer (a GL error), then loops forever with `first += 0`. `TextRenderer` clamps the same setting (`text_renderer.cpp:26`). (`sprite_renderer.cpp:19`, `154-163`, `:95`) | Clamp it to at least 1, and clamp `border >= 0` in `draw_sliced`. |
| `M-UI-04` | `Timeline::sample` reads past the end on NaN. A NaN time, or an infinite time while looping (`fmod(inf, span)` is NaN, and `speed inf` in a cinematic produces it), skips both endpoint checks; `upper_bound` returns `end()` and `m_keys[size()]` is read. (`timeline.hpp:101-126`) | Return an endpoint for non-finite times. |
| `M-UI-05` | The font atlas height has no limit (unlike `SpriteAtlas`), so a large pixel size fails at the GL level instead of with a clear error. (`font_atlas.cpp:511-536`) | Reuse `RectanglePacker` with the same grow-to-fit loop. |
| `M-UI-06` | Cache validation computes `x + width` in `int`, so a damaged cache near `INT_MAX` overflows (undefined behaviour). (`font_atlas.cpp:302`, `sprite_atlas.cpp:356`) | Compare as `width > image.width() - x`. |
| `M-UI-07` | The `.png` check is case-sensitive: on Windows `Heart.PNG` is skipped silently, and the later `find("heart")` throws. (`sprite_atlas.cpp:261`) | Compare case-insensitively. |
| `M-UI-08` | `TextField` replays keys out of order: all typed text first, then Backspace, Delete and arrows. On a slow frame, Backspace then "x" deletes the "x". (`text_field.cpp:167-210`) | Have `WindowInput` keep one ordered list of edit events. |
| `M-UI-09` | `SpriteRenderer` doesn't batch: every call allocates a vector, rewrites offset 0 of the same buffer and issues a draw, every frame, for every control. The caret goes through `draw_sliced` with border 0, making 9 quads, 8 of them empty. (`sprite_renderer.cpp:46`, `114`, `160`) | Batch as `TextRenderer` does (`add`, then `flush`). |
| `M-UI-10` | `scroll_to_caret` and `lay_out_visible_text` call `text_width` inside loops on every `update()`, even unfocused: O(n²). (`text_field.cpp:286-304`, `337-342`) | Skip when nothing changed, and use prefix sums. |
| `M-UI-11` | `arrange` calls `preferred_size()` on each child, and nested groups walk their subtree again: O(controls × depth), done twice per frame. (`layout_group.cpp:13-19`, `40`) | Compute each size once per pass. |
| `M-UI-12` | The "mouse free" hover logic is written three ways, and the differences cause `M-UI-02`. (`clickable.cpp:7`, `text_field.cpp:34`, `layout_group.cpp:74`) | Move it into one `Control` helper. |
| `M-UI-13` | `m_hovered` needs only a background, but drawing needs an atlas and a background, so a panel without an atlas is invisible yet blocks clicks. (`layout_group.cpp:76` vs `:91`) | Use the same condition in both places. |
| `M-UI-14` | They repeat the null-style checks and the `std::optional<TextLayout>` centred-label code, and keep stale copies of the text: `Label::set_text` never updates `m_settings.text`, and `TextField::m_settings.text` is never updated. (`Button`, `Checkbox`, `TextField`, `Label`) | Factor out a label helper and drop the stale copies. |
| `M-UI-15` | `Label` takes `(FontAtlas&, settings)`, while the other controls take `(settings, style)`. (`label.hpp`) | Pick one convention. |
| `M-UI-16` | `box_size()` uses the unchecked sprite, but each state draws its own, so sprites of different sizes misalign. (`checkbox.cpp:100-103`) | Check that all four match. |
| `M-UI-17` | `quad_indices`, the per-quad constants and the orthographic setup are copied. (`sprite_renderer.cpp`, `text_renderer.cpp`) | Share them. |
| `M-UI-18` | `CacheReader::parse_integer` appears twice, and `load_or_fill` and `load_or_pack` have the same shape. (`font_atlas.cpp:150`, `sprite_atlas.cpp:176`) | Move `parse_integer` into `LineParser`, and use `RectanglePacker` for the font atlas. |
| `M-UI-19` | `Tween` blends with `Interpolation<T>`, `Timeline` with operators that `core::rgb` lacks, so `Timeline<core::rgb>` doesn't compile. (`timeline.hpp:7`, `tween.hpp:8-36`) | Use one mechanism. |
| `M-UI-20` | UI code reads the real clock (`steady_clock::now()`, once inside a `const` draw) instead of taking elapsed time as `Tween` and `Timeline` do. (`text_field.cpp:79`, `splash_screen.cpp:52`) | Pass the time in, which also makes them testable. |
| `M-UI-21` | Misleading comments: `ELASTIC_PERIOD` is a frequency factor (2π/3), not a duration; a layout can make a control smaller across, not only "this size, or more"; "On whole pixels" is only true across, so fractional padding blurs nine-sliced edges; groups own controls through `unique_ptr`, not by address. (`easing.cpp:11`, `control.hpp:24`, `layout_group.cpp:55`, `control.hpp:18`) | Fix the comments. |

## 6. Behaviour tree, maths, camera, gizmo and scene

| ID | Problem | Fix |
| --- | --- | --- |
| `M-CORE-01` | `asin(offset.y / offset.length())` is 0/0 when the camera starts at its target, and `clamp` passes the NaN through, so every later position is NaN. (`orbit_camera_controller.cpp:18`) | Use `atan2(offset.y, hypot(offset.x, offset.z))`. |
| `M-CORE-02` | The cinematic file accepts NaN and inf: `from_chars` parses them and they pass the `<= 0` and `< 0` checks. They break `Timeline` ordering or make time infinite (`M-UI-04`). (`camera_timeline.cpp:91-95`, `102`, `118`) | Reject non-finite numbers in `LineParser::parse_float`. |
| `M-CORE-03` | `look_at` breaks when looking straight up or down, or when the eye is at the target: `cross(...).normalized()` is zero (`normalized()` silently returns `*this`) and the view collapses. The orbit controller clamps its pitch, but `CameraTimeline` doesn't. (`mat4.cpp:106-108`, `camera.cpp:55-57`, `72-74`) | Choose another up axis when forward is near-parallel to it. |
| `M-CORE-04` | `mat4::inverse` doesn't check the determinant, so a zero scale produces inf and NaN in picking. (`mat4.cpp:183-189`) | Check against an epsilon and return `std::optional`, or assert. |
| `M-CORE-05` | `Blackboard` deduces the stored type: `set("target", "door")` stores a `const char*`, so `get<std::string>` throws, and `get_or("speed", 0)` returns the fallback when a `float` is stored. (`behaviour/blackboard.hpp:12`, `55`) | Use `std::type_identity_t<T>` so the type must be stated. |
| `M-CORE-06` | `Timeout` ticks its child once after the deadline before aborting it. (`behaviour/decorator_node.cpp:112-123`) | Check the deadline first. |
| `M-CORE-07` | `Cooldown` only arms when the child finishes, so after an abort it can restart immediately. (`behaviour/decorator_node.cpp:131-146`) | Arm it in `on_abort` too, or document it. |
| `M-CORE-08` | The `Retry` comment reads as "N failures are tolerated", but `attempts = 1` means no retry. (`behaviour/decorator_node.hpp:107`) | Reword as "the most times the child is tried". |
| `M-CORE-09` | An empty `Parallel` fails while an empty `Sequence` succeeds, and neither is documented. (`behaviour/parallel.cpp:60-63`) | Pick one rule and document it. |
| `M-CORE-10` | In a `reactive` sequence, every child before the running one restarts each tick, so a multi-tick node such as `Wait` there thrashes. (`behaviour/sequence.hpp:14-17`) | Say so in the comment. |
| `M-CORE-11` | The translate drag is unstable when an axis points at the camera: `closest_on_line` becomes very sensitive (only rejected below about 1e-4 rad), so one pixel can throw the object far away. (`gizmo.cpp:247`, `279-284`, `ray.cpp:44`) | Intersect with a camera-facing plane through the axis. |
| `M-CORE-12` | Every `+`, `*`, `dot` and `operator[]` is out of line with IPO off, so each is a call in hot loops such as `Gizmo::distance_to_ring` (3 × 64 segments per frame). (`vec2.cpp`, `vec3.cpp`, `mat4.cpp:217-225`) | Make them `constexpr` inline in the headers, or enable `INTERPROCEDURAL_OPTIMIZATION`. |
| `M-CORE-13` | Hover picking runs a full 4×4 adjugate inverse per object per frame, although the transform is always translate·rotate·translate. (`scene_object.cpp:55`) | Build the inverse directly, or cache it. |
| `M-CORE-14` | The camera basis and `tan(fov/2)` are computed in four places. (`camera.cpp`, `orbit_camera_controller.cpp:32-34`, `gizmo.cpp:156-160`) | Add `Camera::basis()`, which also puts the `M-CORE-03` fix in one place. |
| `M-CORE-15` | `Scene::bounds()` includes the first object twice. The result is right, but the work is wasted. (`scene.cpp:45-47`) | Loop from the second object. |
| `M-CORE-16` | The behaviour tree is compiled into the executable but used nowhere. (`code/CMakeLists.txt`) | Move it into its own library with tests, or leave it out until something uses it. |
