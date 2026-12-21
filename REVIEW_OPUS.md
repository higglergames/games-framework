# Code review by Opus 5.6: `0.0.1`

This review covers the `0.0.1` branch at `58243ca` ("Fix review items in the graphics module's use, and follow its vertex attribute changes"), with no uncommitted changes: the build files, `code/main.cpp`, `code/game`, `code/game_engine`, the shaders, and the graphics and mathematics modules. It comes after `REVIEW_MAC.md` and `REVIEW_FABLE.md`, and none of their open items is repeated here. Like them, it lists **improvements to the existing code only**.

Line numbers refer to `58243ca`.

Every finding has an ID: `O`, then the area, then a number. Findings from the earlier reviews keep their `M-` and `F-` IDs, and section 1 says where those reviews no longer match the code. Within each area the most serious findings come first.

| Area | Code |
| --- | --- |
| Project, build and modules | `BLD` |
| Platform, OpenGL layer, graphics module and shaders | `GL` |
| Mathematics, behaviour trees, animation and simulation | `CORE` |
| File formats | `FILE` |
| Interface, text and atlases | `UI` |
| Audio | `AUD` |
| The game: `main.cpp` and the demo | `GAME` |

## How it was checked

Five reviewers read the code in parallel, one per group of areas, and each read both earlier reviews first. What could be tested without a window or a device was: test programs compiled the framework's own `.cpp` files unchanged, with stand-ins for the OpenGL functions and the audio device. A row that starts with **Confirmed by running** was reproduced that way. Every other row comes from reading the code. The code behind every row was then read a second time.

| Check | Result |
| --- | --- |
| The game itself | **Not run.** Nothing here was seen in the window, no audio device was opened and nothing was played. Findings about the window, the keyboard and display scales are traced through the code or run on the controls alone. |
| Build | Debug and Release build with 0 compiler and linker warnings, also when configured without the preset. |
| MSVC static analysis (`/analyze`) | 7 distinct warnings in the whole project. All 7 were read, and none is a bug. |
| Damaged files | About 1.43 million damaged or generated inputs, from fixed seeds: 400,000 zlib streams, 200,000 PNGs, 33,000 fonts, 200,000 WAVs, 40,000 Ogg and Vorbis streams, 100,000 each of OBJ and MTL, 15,000 each of camera timelines and settings, 200,000 UTF-8 texts, and the round trips. No crash, memory error or hang. The file findings below come from files made by hand. |
| AddressSanitizer | **Not run.** Its 64-bit libraries aren't installed with this Visual Studio, so nothing links with it. The file tests used an allocator that ends each block at a page that can't be read, and checked iterators in Debug, which miss some overruns on the stack. |
| zlib and UTF-8, against Python | 60,000 damaged zlib streams: all 33,791 that Python accepts decompress to the same bytes. 200,000 broken UTF-8 sequences: no difference. |
| Audio | The real `audio.cpp` and `audio_device.cpp` on a pretend device and a clock that can be moved: mixing, fades, losing the output and getting it back, and four threads calling at once. |
| Behaviour trees | 20,000 random trees of every node kind, 50 ticks each, with random aborts. |
| Wanderer | 5,000 runs of 60 seconds: 3,000 dropped at random places, 2,000 with a jumping mouse. |
| Controls | 60,000 random updates of the text field, 180,000 of the slider, 2,000 random layout groups, 1,500 sets of rectangles to pack. |
| Shaders | All 12 stages compile with `glslangValidator`, and the block offsets it reports match the C++ structs. |
| Other hardware | Only this machine: no second graphics driver, several monitors or non-English Windows. |

## Overall

The code is in good shape. The decoders, the maths, the audio mixing and the behaviour trees passed very large random tests, and what is left sits where those tests don't usually look:

- **Reachable in the demo today.** The text field is wrong at any display scale but 100% (`O-UI-01`). Text over other text can show the wrong letters (`O-GL-01`). A held Enter clicks again and again (`O-UI-02`). A PC that wakes from sleep without an audio output can lose its sound (`O-AUD-01`). The wanderer can stay tipped over (`O-CORE-02`).
- **Files made to do harm.** A small PNG can still take a gigabyte or seconds of work, through limits that count one part and not the sum (`O-FILE-02`, `O-FILE-03`).
- **Promises in comments that the code doesn't keep**, mostly at the edges of the behaviour trees and `Tween`.

The project's rules mostly hold: no default argument was found, data members come last, and only the precompiled headers include standard headers. The exceptions are in `O-GL-05`.

---

## 1. Where the earlier reviews no longer match the code

| ID | Today |
| --- | --- |
| `M-BLD-15` | Still stands, now at `code/CMakeLists.txt:37`. `O-GAME-03` is a second problem with the same path. |
| `M-GL-12` | Its example is out of date: `Mesh` now holds the module's `Buffer` and `VertexArray`, so moves on `OpenGLObject` alone wouldn't remove the `std::deque<part>` (`model.hpp:36`). |
| `F-GL-05` | Still stands, now at `framebuffer.cpp:225-246`. |
| `F-GL-06` | Still stands, but not for the font atlas: OpenGL has guaranteed textures of 16384 x 16384 since 4.1, so 8192 x 8192 always fits. |

---

## 3. Platform, OpenGL layer, graphics module and shaders

| ID | Problem | Fix |
| --- | --- | --- |
| `O-GL-01` | **Confirmed by running.** Text can be drawn with the wrong glyphs. `QuadBatch` skips an upload when a draw has the same quads as "at the last frame", but what it compares with is the last frame that had that many draws. In the demo the status text is draw 0 and the options menu draw 1. Close the menu, let the status grow (hovering an object is enough) and it overwrites the menu's part of the buffer. Reopen the menu when the status is back to its old length: the menu's upload is skipped, and its first letters are wrong until either text changes. Run with 100 and 60 quads: 40 of the menu's 60 were wrong, and stayed wrong. (`quad_batch.hpp:149-160`, `:205-207`, `text_renderer.hpp:16-17`) | After a real upload, forget what later draws left: `m_uploaded.resize(m_frame_draws + 1)`. Correct the comments. |
| `O-GL-02` | `Framebuffer::blit` refuses blits that OpenGL allows, and three comments say OpenGL can't do them. Only two are errors: different sample counts when both sides are multisampled, and different sizes when either is. A framebuffer with 1 sample blitted into the game's 4-sample window at the same size is valid, and throws here. Not hit today: the game never blits. (`framebuffer.cpp:229-240`, `framebuffer.hpp:42-43`, `:46-47`) | Throw only in those two cases, and correct the comments. Do it together with `F-GL-05`. |
| `O-GL-03` | Windows' error texts go into UTF-8 messages in the PC's own code page, as MSVC's `std::system_category().message()` uses `FormatMessageA`. On a Windows whose language has accents, a failed save writes broken characters to `log.txt`. (`platforms/file_replacer.cpp:12`, `code/main.cpp:62`) | Get the text with `FormatMessageW` and convert it to UTF-8, in one function both use. |
| `O-GL-04` | A wrong comment: "The window is already shown, and active unless another app's window came in front meanwhile." `WindowEvents` is made while the window is still hidden, so `m_active` starts false, and showing the window sets it. The behaviour is right. (`platforms/window_events.cpp:23-25`) | Say that it starts inactive, and that `WM_ACTIVATEAPP` follows when the window is shown. |
| `O-GL-05` | Two code rules aren't followed. By-value parameters that aren't `const` in their definitions: `platforms/window.cpp:58`, `window_context.cpp:38`, `:167`, `:208`, `window_input.cpp:5`, `:80`, `window_events.cpp:139`, `:190`. Data members given no value where they are declared: `storage_ring.hpp:81`, `shader_bindings.hpp:35-36`, `:104`, `platforms/file_replacer.cpp:49`, and in the graphics module `vertex_array_attribute.hpp:9-13`. All of them are set before use today. | Add `const`, and `{ }` to the members. |

## 4. Mathematics, behaviour trees, animation and simulation

| ID | Problem | Fix |
| --- | --- | --- |
| `O-CORE-02` | **Confirmed by running.** A wanderer turned with the gizmo can stay tipped over after it is let go. Only `place()` stands it up, and "Catch its breath" never calls it. That is when it is easiest to grab, and time stands still for it while it is held. Turned 90 degrees while tired and released with the mouse beside it, it lay tilted for 2.48 seconds, then snapped upright. (`code/game/wanderer.cpp:411`, `:454-463`, `:468-471`) | In `update()`, when it was held and no longer is, call `place(feet())` once. |
| `O-CORE-03` | **Confirmed by running.** A reactive `Selector` or `Sequence` aborts the old branch after the new one has had its first tick, so the old `on_abort` can undo the new `on_start`. `node.hpp` suggests `on_abort` for "stopping a walk": if "chase" starts the walk and "patrol" then stops it, the chase reports running and never moves. In the demo, `LookAround::on_abort` puts the old heading back over the first turn of running away, a jump of up to 0.9 radians in one frame. (`behaviour/selector.cpp:22-30`, `sequence.cpp:22-30`, `node.hpp:70-72`, `code/game/wanderer.cpp:347-352`) | The new child has to be ticked before it is known to take over, so say in `selector.hpp`, `sequence.hpp` and `node.hpp` that `on_abort` comes after that tick, and must only undo its own state. Drop `LookAround::on_abort`: `turn_towards()` turns smoothly from any heading. |
| `O-CORE-04` | **Confirmed by running.** An exception in a node's first tick leaves its children running, out of reach of `abort()`. `m_running` is only set once `on_tick` returns, so a `Parallel` whose second child throws counts as not running, and `Tree::abort()` does nothing. Its first child then goes on at the next tick without a new `on_start`. Not hit in the demo, but `Blackboard::get` throws by design. (`behaviour/node.cpp:12-20`, `:30-35`) | Set `m_running = true` before `on_start`, and say that a game which catches an exception from `tick()` has to call `abort()`. |
| `O-CORE-05` | **Confirmed by running.** A node that changes its own tree during a tick breaks it, and nothing says it mustn't. `add()` on the composite being ticked moves the list it is looping over: a crash in Debug. `set_root()` destroys the running nodes: a crash. `abort()` is undone when the tick ends, so the node is ticked again without a new `on_start`. Nothing does this today. (`behaviour/composite_node.hpp:15-23`, `selector.cpp:18`, `sequence.cpp:18`, `parallel.cpp:18`, `tree.hpp:29-42`, `:49`, `node.cpp:17-19`) | Say "not from inside a tick" on `add`, `set_child`, `set_root` and `abort`. |
| `O-CORE-06` | **Confirmed by running.** A `Tween` with a delay can be `finished()` without holding its end value, which its comment promises exactly. Taking the delay off again rounds to just under the duration, so `progress()` stays below 1. It happened for 54,030 of 200,000 random delays and durations, and for none without a delay. The difference is far too small to see, but a check with `==` fails. (`tween.hpp:44-47`, `:90-98`) | Return 1 from `progress()` when `finished()`. |
| `O-CORE-08` | **Confirmed by running.** `Timeline::add` takes a key whose time isn't a number, and `sample()` then reads past the last key. `sample()` guards against such a time to sample, but not against such a key. Files can't cause it, as `parse_float` refuses them. (`timeline.hpp:51-56`, `:143-147`) | Throw from `add` when the time isn't finite. |
| `O-CORE-09` | **Confirmed by running.** `Geometry::transformed` with a mirroring matrix swaps indices three by three, also for `box_edges()`, whose indices are lines: 4 of the 12 edges become diagonals. Nothing does this today. (`geometry.cpp:256-262`, `geometry.hpp:51-54`) | Say that `transformed` is only for triangles. |

## 5. File formats

| ID | Problem | Fix |
| --- | --- | --- |
| `O-FILE-02` | **Confirmed by running.** The limit on a PNG's texts counts each one, not the sum. Every `zTXt` chunk may hold 16 MiB and all are kept, so a 1 MB file with an image of 1 x 1 pixel and 64 texts takes 1,042 MB and 3.5 seconds. (`png_file.cpp:33-35`, `:423`, `:437`) | Count the total, and give `Zlib::decompress` what is left of it as the limit. |
| `O-FILE-03` | **Confirmed by running.** Compressed blocks that hold nothing cost time and give no output, so the limit on the output never stops them. Each takes about 13 bytes and builds two tables of 32,768 entries. A PNG of 1.07 MB took 2.0 seconds in Release, and one of 107 KB took 7.1 seconds in Debug. (`zlib.cpp:252`, `:361-428`) | Limit how many blocks in a row may add nothing. |
| `O-FILE-04` | **Confirmed by running.** Recording a showcase key into an empty file breaks the file. `record()` writes the `version` line only when there is no file, so an empty one gets a key without it. The recording reports success, and then the file can't be played or recorded into: "The first line isn't the version". Emptying `showcase.txt` to start over and pressing K does it. A file with only comments goes the same way. (`camera_timeline.cpp:214-239`) | Write the header whenever the text has no version line yet. |
| `O-FILE-05` | **Confirmed by running.** A settings file that is there but can't be opened counts as missing, without a message. The defaults apply, and the next save replaces the player's settings with them. A volume of 0.25, read while another program held the file, came back as 1 and was saved as 1. (`settings_file.cpp:28-33`) | If the file exists and doesn't open, log it, and don't let `save()` replace it. |
| `O-FILE-06` | **Confirmed by running.** One bad checksum in a PNG chunk nobody needs loses the whole image. The header says damaged texts "are left out", but the checksum is compared first and throws, also for chunks that are never read, such as `tIME`. (`png_file.cpp:234-237`, `png_file.hpp:33`) | Skip an optional chunk with a bad checksum, and throw only for the needed ones. |
| `O-FILE-07` | **Confirmed by running.** A number too small for a `float` fails the whole model: `v 1 1e-60 0` gives "'1e-60' is not a valid number", as `from_chars` reports it as out of range. Programs that write out doubles can produce one. (`line_parser.cpp:81`) | When it is out of range, read it as a `double` and convert that. The check for finite numbers still catches the ones that are too large. |
| `O-FILE-08` | **Confirmed by running.** Damaged numbers in a Vorbis codebook give samples that are infinite or not numbers, while the header promises -1 to 1. The mixer makes silence of the second kind, but an infinite one plays at full volume. 102 of 15,270 generated streams did this. (`vorbis_decoder.cpp:666-667`, `vorbis_decoder.hpp:20-21`) | Refuse a codebook whose `minimum` or `delta` isn't finite. Say in the header that samples can pass 1. |
| `O-FILE-09` | A misplaced comment: "Packet types." sits above `MAXIMUM_SAMPLE_RATE`, five lines before the packet types. (`vorbis_decoder.cpp:5`) | Move it to line 10. |

## 6. Interface, text and atlases

| ID | Problem | Fix |
| --- | --- | --- |
| `O-UI-01` | **Confirmed by running.** The text field is wrong at any display scale but 100%. It measures its text with the glyphs' `advance`, which is in the atlas's pixels, and uses it as interface pixels, while `TextLayout` converts. With "Hello world" typed into a field like the star's name field, the caret belongs at 112. At 125% it is at 137, and a click at the end of the text puts it three letters early. At 150% and 200% the text scrolls although it fits, and only 8 and 5 of its 10 letters show. (`text_field.cpp:315`, `:415`) | Divide the advance by the font's `display_scale()` in `keep_text()`, and have `caret_index_at()` use `m_character_starts`, so there is one conversion. |
| `O-UI-02` | **Confirmed by running**, on the controls alone. Holding Enter or Space clicks the focused control again at every repeat of the key: 30 repeats switched a checkbox 30 times. On the options menu's "Fullscreen", that switches the window back and forth, and saves the settings each time. F11 is protected from this. (`layout_group.cpp:100-114`, `clickable.cpp:38-51`, `control.hpp:64-67`) | In `LayoutGroup::move_focus`, skip Enter and Space unless `input.was_key_pressed()` says so. Arrows should go on repeating, for the sliders. |
| `O-UI-03` | **Confirmed by running.** A text field with no room for text throws when its text is deleted. `scroll()` returns early and leaves `m_first_visible` as it was, which can then be past the end of the text, and `substr` throws `std::out_of_range`. Not reached in the demo, whose field is always 150 pixels wide. A field stretched in a narrow group gets there. (`text_field.cpp:332-335`, `:400`) | Before the early return: `m_first_visible = std::min(m_first_visible, m_caret);`. |
| `O-UI-04` | **Confirmed by running.** The sprite atlas can use the wrong pixels for good. Its PNG and its text file are replaced one after the other, and the text file is compared with the images, but the PNG only by its size. When one of the two writes fails, or two copies of the game write at once, the text of one set of sprites can end up beside the picture of another. If both are the same size, it loads like that at every start until an image changes. Debug and Release share the cache folder but have their own `sprites/`. Unlikely, but nothing notices it. (`sprite_atlas.cpp:398-408`, `:458-468`) | Put a fingerprint of the picture in the text file, check it when loading, and raise `CACHE_VERSION`. Or keep the text inside the PNG, as `FontAtlas` does. |
| `O-UI-05` | **Confirmed by running.** Text set from code isn't kept to one line. `set_text()` and `settings.text` keep line breaks and tabs, which the layout draws as such and the field measures as a missing glyph. "ab", a line break and "cd" are drawn out of the bottom of the field, with the caret in the wrong place. Not reached today: typing drops these characters, and the demo sets no text. (`text_field.cpp:133-150`, `:406-417`) | Drop characters below 32 in `set_text`. |

## 7. Audio

| ID | Problem | Fix |
| --- | --- | --- |
| `O-AUD-01` | **Confirmed by running**, on a pretend device. Waking from sleep without an audio output makes hours of sound at once. While there is no output, the audio thread makes the sound that was missed and throws it away, with no limit on how much, and the clock it uses goes on while the PC sleeps. After 1 hour it was silent for another 18.3 seconds, took 6.32 GB, and kept 5.21 GB, as the mix buffers never shrink. After 8 hours, with 8 GB to use, it ran out of memory, and there was no sound until the next start. (`platforms/audio_device.cpp:418-425`, `:429-432`, `audio.cpp:244-249`) | Make at most about 1 second of missed sound, and set `unheard_until = now` when it was more. |
| `O-AUD-02` | While there is no output, the same error is logged at every try, every 2 seconds: about 1,800 lines an hour in `log.txt`, which bury everything else. (`platforms/audio_device.cpp:18`, `:364`, `:412-416`) | Log it when the output is lost, and again only when the message changes. |

## 8. The game

| ID | Problem | Fix |
| --- | --- | --- |
| `O-GAME-02` | **Confirmed by running.** The warning that the player's folder can't be made never reaches the log. `user_directory()` writes it before `log_output_without_console()` has opened the log, so in Release it goes nowhere. The settings and the log then move beside the executable without a word. (`code/main.cpp:62`, `:128-130`) | Return the reason along with the folder, and log it once the log is open. |
| `O-GAME-03` | **Confirmed by running.** With the repository in a folder whose name isn't plain ASCII, recording a showcase key replaces the showcase. `/utf-8` makes `SOURCE_DIRECTORY` UTF-8, but `std::filesystem::path` reads it in the PC's code page. From a folder named `repó`, K made a second folder with a garbled name, wrote a new file with one key there, and copied it over the 8 keys next to the executable. `D:\frameworks` isn't affected. (`code/game/showcase.cpp:14`) | Use `Utf8::to_path(SOURCE_DIRECTORY)`. |

---

## What is solid

Each of these was checked, and found correct.

- **The decoders, on damaged files.** None of the 1.43 million inputs caused a crash, a hang or an exception that isn't a `std::exception`. The most memory any random file took was 105 MB.
- **Round trips.** Compressed data, PNG pixels and texts, settings and recorded camera keys come back exactly. A failed save keeps the old file and leaves no `.tmp`.
- **The ring buffers.** 28,142 writes through the real `UniformRing` and `StorageRing`, growing in the middle of a frame: none was outside its buffer or misaligned. They need no fences, as `glNamedBufferSubData` is ordered by the driver.
- **Blocks and vertex attributes.** The std140 and std430 offsets match between GLSL and C++. All 8 `vertex_array_attribute` uses set every field and match their shader's inputs.
- **State between passes.** Every pipeline sets all its states, depth writes are on at each clear, and the viewport is set again after the shadow pass.
- **Window errors.** An exception in a frame drawn while the window is dragged is kept, ends the drag, and is thrown again outside Windows' own code. The window, the context and the temporary window are cleaned up on every error path that was traced.
- **Behaviour trees, in normal use.** In 20,000 random trees, every start was followed by one finish or abort, and nothing was left running.
- **The wanderer's way round the house.** In 5,000 minutes it never crossed a wall, left the yard or got stuck.
- **The gizmo and the camera.** 14,149 drags with the real `gizmo.cpp`, also straight down an axis and on rings seen edge-on: no jump and no value that isn't a number. 100,000 trips from the screen to a ray and back agree to 8e-7.
- **Rays and boxes.** 20,000 random cases agree with brute force.
- **The mixer.** 57,330 samples of music match the decoder's output exactly. Losing the output and getting it back keeps the music in its place, and four threads calling at once caused no crash or hang.
- **Audio threading.** Decoding and freeing tracks happen outside the lock. The thread is joined before what it uses goes, and no COM object was left at the end.
- **The text field at 100%, the slider and the layouts.** The text field matched a simple model over 60,000 updates. The slider's value stayed in range and on its steps over 180,000.
- **The rectangle packer and the rasterizer.** No overlap in 1,500 sets. 20,000 random outlines gave no error.
- **The font atlas cache.** Cut or damaged 150 times, it was never used, and always made again correctly.
- **Start-up and shutdown.** The order in `main`, `Game` and `run()` is right, and callbacks are cleared before what they refer to goes.
