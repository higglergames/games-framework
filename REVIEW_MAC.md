# Code review: `0.0.1`

This review covers the `0.0.1` branch at `fc43f94` ("Add a showcase mode that flies the camera along a timeline") and its five submodules. It lists **improvements to the existing code only**. It proposes no new features.

Line numbers refer to that commit. The code is Win32-only, so it was read rather than built on Windows. The platform-independent parts, such as the decoders and the rasterizer, were compiled with `clang++ -std=c++2b -Wall -Wextra -Wpedantic`. Two findings were confirmed by running them: the rasterizer underflow and the UTF-8 decoding, both since fixed.

Every finding has an ID: `M` for this Mac review, then the area, then a number. For example, `M-GL-04` is a finding in "Platform and OpenGL layer". `REVIEW_WIN.md` refers to these IDs when it reports what has changed.

| Area | Code |
| --- | --- |
| Project, build and submodules | `BLD` |
| Platform and OpenGL layer | `GL` |

## Overall

The code is careful and well commented:

- The RAII OpenGL wrappers clean up properly, even when a constructor throws.
- The std140 block sizes match the GLSL.
- The zlib, PNG and TTF decoders are correct on well-formed input, including the Paeth filter, Adam7 interlacing, sub-byte bit depths and the CRC and Adler checks.
- The behaviour tree resets and aborts its children correctly.
- The text field edits a `std::u32string`, which avoids the usual mix-up between bytes and code points.

Most of the real problems sit at the edges:

- unchecked degenerate input, such as NaN or infinite values, zero sizes and hostile files;
- no tests, so mistakes stay silent.

The main structural debt is the 700-line `main()`, plus code copied between the renderers, the atlases and the UI controls.

---

## 1. Project, build and submodules

| ID | Problem | Fix |
| --- | --- | --- |
| `M-BLD-02` | The C++ standard is only set in the preset. Configuring without it falls back to the compiler's default, and `<print>`, `<format>` and `std::ranges::contains` then fail to compile. (`CMakePresets.json`) | Put `target_compile_features(games-framework PRIVATE cxx_std_23)` on the target, and keep the preset for the build folder only. |
| `M-BLD-09` | Empty scaffolding: `graphics/core`, `graphics/opengl`, `graphics/vulkan`, `platforms/core` and `platforms/{windows,macos,linux}` are empty, while the real platform and graphics code lives in `code/`. The layout suggests a structure the code doesn't have. (`modules/`) | Move the code into its modules, or drop the empty folders until they hold something. |
| `M-BLD-10` | The maths is split in two: the module holds only `core::rgb`, while `vec2`, `vec3`, `mat4`, `aabb` and `ray` live under `math::` in `code/`. (`mathematics-module`, `code/mathematics`) | Put them together under one namespace. |
| `M-BLD-12` | Namespaces are inconsistent: `behaviour::`, `math::` and `platform::` exist, but every other class sits in the global namespace. (everywhere) | Pick one framework namespace. |
| `M-BLD-13` | The precompiled header holds every std header, and no source file includes what it uses. Each header should still compile on its own, which matters once code moves into the submodules. (`code/headers.hpp`) | Keep the PCH, but add the real includes. |
| `M-BLD-15` | `SOURCE_DIRECTORY` is compiled into the binary, so the recording feature writes into the source tree of whichever machine built it. (`code/CMakeLists.txt:15`, `main.cpp:377`) | Guard it, for example Debug only or a CMake option. |
| `M-BLD-17` | No tests. The maths, decoders, UTF-8 code and timeline are pure, testable code, and tests would have caught several bugs below. (build) | Add an `add_test` target. |

## 2. Platform and OpenGL layer

| ID | Problem | Fix |
| --- | --- | --- |
| `M-GL-02` | A missing `.mtl` file fails the whole model, although the header says parts with an unknown material use the default material: `TextFile` throws for a missing `mtllib`. (`model.cpp:25-30`, `model.hpp:8-10`) | Catch per library and fall back to the defaults, or fix the comment. |
| `M-GL-04` | Buffers aren't validated. Size 0 is `GL_INVALID_VALUE` and leaves the buffer without storage; `update()` checks neither `offset + size` nor that the buffer is dynamic. (`buffer.cpp:6`) | Throw on empty data, and store the size and flags. |
| `M-GL-05` | `Texture` defaults to mipmaps, even for empty render targets. Only level 0 is drawn into, so minified reads sample undefined levels. `ShadowMap` only avoids it by opting out. (`texture.hpp:50`) | Default to no mipmaps for the empty-texture constructor. |
| `M-GL-09` | Creation checks are inconsistent: six wrappers throw when `id() == 0`, but `Buffer` and `VertexArray` don't. (GL wrappers) | Check once, in the `OpenGLObject` constructor. |
| `M-GL-10` | Per-object uniforms are uploaded for every draw: two `glNamedBufferSubData` calls into the same UBOs, with the scene drawn twice per frame, which makes the driver stall or version the buffers. The shadow pass also uploads the material, which `shadow_depth.*` never reads. (`renderer.cpp:36-44`) | Write all per-object blocks once per frame into one UBO and select each with `glBindBufferRange`, or at least skip the material in the depth pass. |
| `M-GL-12` | The GL wrappers can't be moved: copy is deleted, no move is declared, and the reference member rules out assignment. This is why `model.hpp:31` needs a `std::deque<part>`. (`opengl_object.hpp:16-18`, `:46`) | Store a pointer, and add moves that zero the source id. |
| `M-GL-13` | `create()` and `destroy()` are written out nine times. (9 wrapper classes) | A small policy (two function-pointer template parameters) would remove about 100 lines. |
| `M-GL-16` | The blocks are duplicated per shader (`Camera` ×3, `Model` ×3, `Light` ×2, `Material` ×2), and each copy must also match `renderer.hpp`. (GLSL) | `ShaderStage` already passes a count to `glShaderSource`, so prepend a shared `common.glsl`. |
| `M-GL-17` | Each owns a `Texture` plus a `TextureSampler` with an identical `bind(unit)`, and several create identical samplers. (`ShadowMap`, `FontAtlas`, `SpriteAtlas`, `SplashScreen`) | Add a `SampledTexture` type, or share samplers. |
