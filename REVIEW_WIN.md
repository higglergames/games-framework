# Code review on Windows: `0.0.1`

This review covers the `0.0.1` branch at `b6f0a87` ("Draw the splash screen at the window's current size"). That is three commits after the Mac review in `REVIEW_MAC.md` (`fc43f94`). Those commits added the audio (WASAPI, a WAV reader and a Vorbis decoder), the `Slider`, the options menu, `SettingsFile` and borderless fullscreen. Like the Mac review, it lists **improvements to the existing code only** and proposes no new features.

Line numbers refer to `b6f0a87`.

Every finding has an ID. New findings start with `W`, then the area, then a number. Findings from the Mac review keep their `M-` IDs, and section 1 gives their status today.

| Area | Code |
| --- | --- |
| Window, fullscreen and settings | `WIN` |
| Input routing and UI | `UI` |
| Audio | `AUD` |
| Decoders, maths, timeline and behaviour tree | `CORE` |

## How it was checked

Unlike the Mac review, this one could build and run everything:

| Check | Result |
| --- | --- |
| Build with `/W4 /permissive-` (plus the off-by-default C4265, C4062 and C4826) | 1 real warning: the unused `opengl` parameter in `texture.cpp:126` (`M-GL-14`). 3 C4265 notes on parser classes; they are harmless, because the base destructor is protected. |
| Corrupted files fed to the decoders. A Debug build with checked iterators, so every `std::vector`/`std::span` access is bounds-checked. Random byte flips, overwritten runs and truncation. | **No crash and no hang** in 1,500 Vorbis files (`music.ogg`), 800 fonts (`default.ttf`), 3,000 WAV files and 3,400 PNG files (the PNG chunk CRCs were recomputed after mutating, so the damage reached the decoder). |
| Tapping the real Alt key, then F10, with the game in front | **Confirmed: the game freezes** (`M-GL-01`). Frames stop changing until the next key is pressed. A posted `WM_SYSKEYUP` doesn't trigger it; real input does. |
| Holding the options menu's Quit button, then losing focus | **Confirmed: the game quits** (`M-UI-01`). |
| CPU use while minimised (`M-LOOP-06`) | **Not confirmed here.** 0.14 s of CPU in 3 s while minimised, against 0.09 s while shown. The NVIDIA driver still throttles `SwapBuffers`. Other drivers may not, so `WaitMessage` while minimised is still worth adding. |
| AddressSanitizer | Not run. Only the 32-bit ASan runtime is installed with Visual Studio 18, and the project builds x64. Installing the x64 "C++ AddressSanitizer" component would let it run. |

The fuzzing found no crashes, but it isn't proof. Several of the Vorbis findings below need inputs that random byte flips rarely produce, because they sit deep in the bit-packed setup header.

## Overall

The new code holds up well:

- The Vorbis decoder is correct on real files. It decodes the 184 s test track to exactly the length its last granule gives, and its IMDCT matches the direct formula to about 1e-14.
- Nothing crashed in thousands of damaged files.
- Fullscreen follows the standard `GetWindowPlacement`/`SetWindowPlacement` pattern.
- The new controls validate their styles.

The problems are the same kind the Mac review found, at the edges:

- input state that isn't cancelled when focus or the menu changes;
- Win32 system keys;
- unchecked header fields in a file format;
- the audio thread, where an exception or a high sample rate isn't contained.

Of the Mac review, two items are fixed (the build typo and the splash viewport), three are partly fixed, one isn't reproducible here, and the rest still stand. `main()` has grown to about 900 lines.

## Fix first

| # | IDs | What |
| --- | --- | --- |
| 1 | `M-GL-01` | Alt and F10 freeze the game. Confirmed with the real keyboard. |
| 2 | `M-UI-01`, `W-UI-01` | Losing focus clicks whatever is held, and can now quit the game or switch fullscreen. |
| 3 | `W-AUD-01` | Music at more than twice the output rate erases past the end of its buffer. |
| 4 | `W-AUD-02`, `W-AUD-03` | The Vorbis setup header isn't fully checked: floor book numbers, and codebook sizes that overflow. |
| 5 | `W-AUD-04` | An exception on the audio thread ends the process. |
| 6 | `M-BLD-03` | Turn on `/W4 /permissive-`. It costs one fix today (`texture.cpp:126`). |

---

## 1. Status of the Mac review

**Every `M-` item not in this table is still present, at the line numbers the Mac review gives.** None of the files they point to changed, apart from `main.cpp` and `platforms/window_events.cpp`.

| ID | Problem | Fix |
| --- | --- | --- |
| `M-BLD-01` | **Fixed.** The stray `e` is gone. (`camera_timeline.cpp`) | |
| `M-LOOP-03` | **Fixed.** `draw_splash` binds the window at its current size. (`main.cpp:117`) | |
| `M-LOOP-01` | **Partly fixed.** Hover over the panel no longer moves the gizmo, but a drag can still resume and jump. (`main.cpp:790`) | See `W-UI-02`. |
| `M-LOOP-02` | **Partly fixed.** The controller skips only while the options menu is open. The wheel over the star panel still zooms, and a middle-drag starting on it still orbits. (`main.cpp:645-648`) | Skip it whenever the UI has the mouse. |
| `M-UI-14` | **Partly fixed.** `Button::set_label` and `Checkbox::set_label` now update their settings. `Label::set_text` and `TextField::set_text` still leave stale copies. (`label.cpp`, `text_field.cpp`) | Drop the stale copies. |
| `M-GL-01` | **Confirmed.** Freezes with the real keyboard. `WM_SYSCHAR` is now swallowed for Enter only, so Alt+letter still beeps. (`platforms/window_events.cpp:138-148`) | Return 0 for `WM_SYSCOMMAND` when `(w_param & 0xFFF0) == SC_KEYMENU`, and swallow every `WM_SYSCHAR`. |
| `M-UI-01` | **Confirmed, worse.** Buttons now have `on_click` actions: holding Quit and pressing Alt+Tab quits, and holding Fullscreen switches it and saves. (`clickable.cpp:20-24`, `platforms/window_events.cpp:157`) | Let `WindowInput` report a lost focus, and have `Clickable` and `Slider` drop `m_held`/`m_dragging` without clicking (see `W-UI-01`). |
| `M-LOOP-06` | **Not reproduced.** See "How it was checked". (`platforms/window_events.cpp`) | Still worth a `WaitMessage` while minimised. |
| `M-LOOP-07` | **Worse.** `main()` is about 900 lines. (`main.cpp:64-972`) | As in the Mac review. |
| `M-LOOP-08` | **Worse.** `executable_directory()` is called 11 times. (`main.cpp`) | As in the Mac review. |
| `M-UI-12` | **Worse.** The hover logic is now written four ways; `Slider` copies it. (`slider.cpp:36`) | As in the Mac review. |
| `M-UI-09` | **Worse.** About 15 more unbatched draw calls while the menu is open. (`sprite_renderer.cpp`) | As in the Mac review. |
| `M-GL-15` | **Worse.** Binding points gained splash block 6 and texture unit 3. (`splash_screen.cpp`, `main.cpp`) | As in the Mac review. |
| `M-BLD-13` | **Worse.** The new files also rely on the PCH, for example `ifstream`, `map`, `from_chars` and `println` in `settings_file.cpp`. (`settings_file.cpp` and the other new files) | As in the Mac review. |
| `M-GL-07` | **Worse.** Now also affects fullscreen. (`platforms/window.cpp:30`) | See `W-WIN-04`. |
| `M-BLD-05` | **Worse.** Settings and audio failures go only to the console's stderr. (`code/CMakeLists.txt`) | See `W-WIN-13`. |
| `M-LOOP-04` | **Still present, moved.** (`main.cpp:662`) | As in the Mac review. |
| `M-LOOP-05` | **Still present, moved.** Worse than described. (`main.cpp:669`) | See `W-CORE-03`. |
| `M-LOOP-10` | **Still present, moved.** The two `arrange_star_panel()` calls. (`main.cpp:686`, `:771`) | As in the Mac review. |

## 2. Window, fullscreen and settings

| ID | Problem | Fix |
| --- | --- | --- |
| `W-WIN-01` | Alt+Enter also presses Enter, because the Enter from `WM_SYSKEYDOWN` is recorded like any other press. Typing a star name and pressing Alt+Enter switches to fullscreen and also renames the star; during the splash it also skips the logo. (`main.cpp:591`, `text_field.cpp:162`, `splash_screen.cpp:70`) | Consume Enter when the shortcut fires. |
| `W-WIN-02` | One frame is drawn at the wrong scale after the Fullscreen checkbox. It resizes the window after this frame's `was_resized()` check, so that frame has the new viewport but the old camera aspect, text and sprite projections and menu `window_size`. F11 doesn't do this, because it switches before the check (`:591`). (`main.cpp:698` vs `:616`) | Note the request, and switch at the top of the next frame. |
| `W-WIN-03` | The checkbox can disagree with the window. If `GetMonitorInfoW` fails, `Window::set_fullscreen` returns without switching, but the lambda still ticks the checkbox with the requested value. (`main.cpp:430-435`, `platforms/window.cpp:69-73`) | Tick it from `window.fullscreen()` after the call. |
| `W-WIN-04` | Not DPI-aware (`M-GL-07`), which now affects fullscreen too. At 150% scaling `rcMonitor` is virtualised, so the game renders at two thirds of the resolution and Windows stretches it, blurring the text. (`platforms/window.cpp:30`, no manifest) | Declare per-monitor v2 awareness (`SetProcessDpiAwarenessContext` or a manifest), use `AdjustWindowRectExForDpi`, and handle `WM_DPICHANGED`. |
| `W-WIN-05` | Fullscreen doesn't follow display changes: no `WM_DISPLAYCHANGE` handling, so after a resolution change or an unplugged monitor the window no longer covers its monitor. (`platforms/window_events.cpp`) | Re-apply `rcMonitor` while fullscreen. |
| `W-WIN-06` | Suspected: Fullscreen from a maximised window keeps `WS_MAXIMIZE`, and Windows can later refit a maximised window to the work area, leaving a taskbar gap. (`platforms/window.cpp:77`) | Restore first if `IsZoomed`, and remember that it was maximised. |
| `W-WIN-07` | Settings next to the exe can't be saved under Program Files: a 64-bit process without a manifest gets no UAC file virtualisation, so each save fails, and the message only goes to stderr. The same applies to `cache/` and the K recording. (`main.cpp:75`) | Use `%LOCALAPPDATA%` (`SHGetKnownFolderPath`), and fall back to the exe folder. |
| `W-WIN-08` | If the rename fails (read-only `settings.txt`, or held open by an editor or antivirus), `settings.txt.tmp` stays behind. The data is never flushed before the rename, so a power cut can leave an empty file. (`settings_file.cpp:117-152`) | Remove the `.tmp` on failure. Use `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING \| MOVEFILE_WRITE_THROUGH)` or `ReplaceFileW` after the file is closed. |
| `W-WIN-09` | Notepad's "UTF-8 with BOM" makes the first name `\xEF\xBB\xBFvolume.effects`, which is ignored silently. (`settings_file.cpp:33-37`) | Strip a BOM on the first line. |
| `W-WIN-10` | Volumes are saved with float noise: `0 + 7 * 0.05f` is `0.35000002`, and `std::format("{}")` writes exactly that. (`settings_file.cpp:112`, `slider.cpp:135`) | Compute the step as `index / round(1 / step)`, or round to a few decimals when saving. |
| `W-WIN-11` | F11 in `--showcase` writes `settings.txt`, so recording a demo in fullscreen changes the next normal start. (`main.cpp:430-435`) | Don't save from the showcase. |
| `W-WIN-12` | Suspected: No messages are pumped between the splash fade-in and the main loop. A load over about 5 s makes Windows mark the window "Not Responding". (`main.cpp:145-573`) | Pump messages between load steps. |
| `W-WIN-13` | Settings and audio failures are reported only on the console (`M-BLD-05`), which is why `W-WIN-07` stays invisible. (stderr) | Show them where the player sees them, or log to a file. |
| `W-WIN-14` | Nothing pauses in the background: no `WM_ACTIVATEAPP` handling, so after Alt+Tab the game renders at full rate and the music keeps playing. (`platforms/window_events.cpp`) | Lower the frame rate and mute when inactive, or say in a comment that running on is intended. |

## 3. Input routing and UI

| ID | Problem | Fix |
| --- | --- | --- |
| `W-UI-01` | Stale held state survives the menu closing and opening. Hold the left button on Quit, press Escape, release, and reopen with the mouse over Quit: the first update sees "held, released, hovered" and the game quits. The star panel isn't updated while the menu is open, so its buttons can do the same, and a slider left dragging jumps to the mouse on reopening. (`options_menu.cpp:95-102`, `main.cpp:706-709`) | Add a virtual `Control::cancel_input()` that clears hover, hold and drag. Call it when the menu opens or closes, on the star panel when the menu opens, and on focus loss (which also fixes `M-UI-01`). |
| `W-UI-02` | A gizmo drag can still resume and jump. On the frame the button is released over the panel, `gizmo.update` is skipped, so the drag never ends; pressing on the panel and dragging off continues it. Opening the menu mid-drag does the same. (`main.cpp:790`) | Always update the gizmo while it drags, or add `Gizmo::cancel()` and call it when the UI takes over. |
| `W-UI-03` | Actions can change the list being looped over, which is undefined behaviour: an action that adds an action to its own control, adds a control to a group being updated, or destroys its control or the menu. (`clickable.cpp:30`, `slider.cpp:172`, `layout_group.cpp:66-69`) | Loop by index over a size taken first, or copy the list. Document that actions mustn't destroy their control. |
| `W-UI-04` | The wheel doesn't move a slider on precision touchpads: 0.2 of a notch adds 0.01, and rounding to the 5% step snaps it back. (`slider.cpp:59`) | Keep the leftover in the slider, or move a whole step in the wheel's direction. |
| `W-UI-05` | `Checkbox::toggled()` is just `clicked()`, so it stays true while the checkbox isn't updated. That is why `OptionsMenu::fullscreen_toggled` needs its `m_open` guard. (`checkbox.cpp:77`, `options_menu.cpp:126`) | Compare the state before and after the click. |
| `W-UI-06` | A slider narrower than its handle runs backwards: below one handle width `right_end() < left_end()`, `value_at` always gives the minimum, and the handle moves left as the value grows. A layout group can squeeze it that far. (`slider.cpp:142-158`) | Clamp the travel to at least 0. |
| `W-UI-07` | `std::clamp` passes NaN, so `set_value(NaN)` draws the handle at NaN and the label shows "nan%". Infinite bounds pass the range check. (`slider.cpp:12`, `:129-131`) | Treat non-finite values as the minimum, and require finite bounds. |
| `W-UI-08` | The effects slider plays a click on every step, so a fast drag starts one overlapping voice per frame. (`options_menu.cpp:60-64`) | Play it when the drag ends, or limit how often it plays. |
| `W-UI-09` | The menu is only placed in `update()`. If anything opens it after `update()`, such as a button action, the first frame draws it at (0, 0) with size 0. (`options_menu.cpp:108`) | Arrange it in `open()` as well. |
| `W-UI-10` | A label wider than its control draws outside it: a negative `space` moves centred and right-aligned text left of the control. (`label.cpp:20`) | Clamp `space` to at least 0. |
| `W-UI-11` | The text renderer uploads twice per frame while the menu is open: two `draw()` calls alternate the contents, so "same as last frame" always fails. Both go to offset 0 of one buffer, which stays correct but can stall. (`main.cpp:933`, `:946`, `text_renderer.cpp:72-77`) | Draw all text once per frame, or upload the second batch at an offset. |
| `W-UI-12` | `SpriteRenderer` re-uploads its projection on every draw call, although it only changes on resize. (`sprite_renderer.cpp:149`) | Upload it in `set_viewport_size`. Batching (`M-UI-09`) would remove the rest. |
| `W-UI-13` | The UI blends in linear space. With the sRGB framebuffer, the menu's 59% black shade over white comes out at about 172 (sRGB) instead of the 105 an art tool shows, so translucent sprites look lighter than drawn and light text on dark looks thinner. (`main.cpp:106`, `pipeline.cpp:40-44`) | Document it, or correct the alpha for UI. |
| `W-UI-14` | Suspected: The nine-slice middle may bleed at its edges: linear filtering samples right on the border between corner and middle texels. (`sprite_renderer.cpp:111-112`) | Inset the middle's UVs by half a texel. |

## 4. Audio

| ID | Problem | Fix |
| --- | --- | --- |
| `W-AUD-01` | After the last frame of a buffer, `music.position += step` can pass the decoded frames when `step > 2`; a 96 kHz OGG on a 44.1 kHz output is enough. `played * channels` then exceeds `frames.size()`, and the `erase` is undefined behaviour. (`audio.cpp:296-299`) | Clamp `played` to the decoded frames, and cap the accepted sample rate (for example 192 kHz). |
| `W-AUD-02` | The floor masterbook and subclass book numbers are never checked against the number of codebooks, then used as indices. A floor naming codebook 200 in a file with one codebook reads out of bounds on the first audio packet. (`vorbis_decoder.cpp:612`, `:619`, `:825`, `:841`) | Check them, as `read_residue` already does. |
| `W-AUD-03` | `entries * dimensions` is an `int` multiply of up to 2^24 × 65535, which overflows, and is then allocated before the "cut off" check. About 30 bytes of header can ask for terabytes. (`vorbis_decoder.cpp:552`, `:556`, `:567`, `:563`) | Multiply in 64 bits, and reject a codebook whose entries can't fit in the bits left in the packet. |
| `W-AUD-04` | `m_render` decodes Vorbis, which allocates. Any exception escapes the `jthread` and calls `std::terminate`. (`platforms/audio_device.cpp:207`) | Catch around the render call, write silence, and stop the stream. |
| `W-AUD-05` | Voices pile up once the output is lost. `play()` only checks `m_device != nullptr`; after the device thread stops (headphones unplugged), `render` never runs again, and each click adds a voice that is never removed. (`audio.cpp:41`, `:81`, `platforms/audio_device.cpp:187-191`) | Check `m_device->running()`. |
| `W-AUD-06` | `client` and `render_client` are declared before `com` and `event`, so they are released after `CoUninitialize`, and the event is closed while the client using it is alive. (`platforms/audio_device.cpp:110-115`) | Declare `ComScope`, then `Event`, then the `ComPtr`s, or `Reset()` them before returning. |
| `W-AUD-07` | Multichannel Vorbis loses the right channel. The downmix takes channels 0 and 1 as left and right, which holds for WAV, but Vorbis orders 3 channels L, C, R and 5.1 FL, FC, FR, RL, RR, LFE. (`sound.cpp:12-25`, `audio.cpp:261`) | Use the Vorbis channel order, or mix down properly. |
| `W-AUD-08` | The start of a stream isn't trimmed: the first audio page's granule is never compared with the frames decoded. A stream that says to skip leading samples plays them, and its end is over-trimmed. (`vorbis_decoder.cpp:234`, `:267`, `:294`) | Handle the first granule as libvorbisfile does. |
| `W-AUD-09` | Heavy work runs inside the shared mutex on the high-priority thread. The audio thread decodes Vorbis (about 15 allocations a packet) under the lock, so `play()` and the volume setters wait. In the other direction, `play_music` can free a whole OGG file under the lock, and `stop()` a sound's samples; Windows locks don't pass on priority. (`audio.cpp:156-189`, `:96`) | Decode ahead on a worker thread into a ring buffer, keep scratch buffers in the decoder, and send commands through a queue. |
| `W-AUD-10` | No recovery when the output changes. On `AUDCLNT_E_DEVICE_INVALIDATED` the thread ends and the game is silent until restarted; a new default device isn't followed. The `ReleaseBuffer` result is ignored. (`platforms/audio_device.cpp:187-191`, `:209`) | Register an `IMMNotificationClient`, and reopen on either event. |
| `W-AUD-11` | The promise is captured by reference, so `get()` can return and destroy `opened` while the thread is still inside `set_value()`. Formally undefined behaviour. (`platforms/audio_device.cpp:84-87`) | Move the promise into the thread. |
| `W-AUD-12` | Suspected: A hostile floor can push `final_points` far out of range, and `render_point` then overflows `int`. Valid files never do this. (`vorbis_decoder.cpp:894`, `:898`, `:85`) | Mask the values as libvorbis does (`& 0x7fff`). |
| `W-AUD-13` | The `fmt ` chunk size isn't checked: a chunk shorter than 16 bytes reads its bit depth from whatever follows. In bounds, but wrong. (`wav_file.cpp:68-73`) | Require at least 16 bytes. |
| `W-AUD-14` | NaN reaches the output: float WAV samples and `set_volume(NaN)` pass through `std::clamp`. (`audio.cpp:123`, `wav_file.cpp`) | Reject non-finite volumes, and replace NaN samples with 0. |
| `W-AUD-15` | The equal-power pan is 1 in the centre but √2 (+3 dB) hard left or right, so a full-volume sound panned all the way clips. (`audio.cpp:310`) | Scale it so the maximum is 1, or document it. |
| `W-AUD-16` | `stop`, `stop_sounds`, `stop_music` and replacing the music cut instantly, which clicks. (`audio.cpp`) | Fade out over about 5 ms. |
| `W-AUD-17` | A track's own volume can't change after it starts; only the music group volume can. (`audio.cpp`) | Let it change. |
| `W-AUD-18` | The comment says a damaged packet adds silence. A rejected packet adds nothing, and a truncated one decodes partly. (`vorbis_decoder.hpp:22`) | Fix the comment. |
| `W-AUD-19` | The comment header's "vorbis" signature and the mode's window and transform types aren't checked. (`vorbis_decoder.cpp`) | Check them. |
| `W-AUD-20` | Locals share their type's name (`floor floor`, `residue residue`, `mode mode`); `VorbisDecoder::floor` hides `std::floor` in the class; `mode mode;` and `packet result;` aren't brace-initialised. (`vorbis_decoder.cpp`, `ogg_reader.cpp:44`) | Rename, and brace-initialise. |

## 5. Decoders, maths, timeline and behaviour tree

These are new findings. Every `M-FMT` and `M-CORE` item still stands.

| ID | Problem | Fix |
| --- | --- | --- |
| `W-CORE-01` | A NaN ray hits every box at distance 0: `std::max(0.0f, NaN)` is 0 and `std::min(inf, NaN)` is inf, so "no overlap" never fires. A singular `inverse()` (`M-CORE-04`) or a NaN camera (`M-CORE-01`) makes hover pick the first object. (`mathematics/aabb.cpp:81-86`) | Return no hit if the ray isn't finite. |
| `W-CORE-02` | Smooth timelines overshoot at a jump. Same-time keys make a jump, but the tangent is taken across it: with keys 0, 0, 10, 10 at times 0, 1, 1, 2, the camera dips to −1.25 between the first two keys, which are both 0. (`timeline.hpp:180-187`) | Use a one-sided tangent when a neighbour has the same time. |
| `W-CORE-03` | Float time stops after about 6 days at 60 fps (`M-LOOP-05` underestimated it): slow after 1.5 days, double speed after 3, stopped after 6, so a looping showcase freezes and `Wait` never ends. `speed 3e38` reaches infinity within about 70 frames, and `loop` makes it NaN, so the NaN guard (`M-UI-04`) must go in `Timeline::sample`, not only the parser. (`main.cpp:669`, `behaviour/tree.cpp:17`, `tween.hpp`) | Wrap the showcase time when it loops, and use `double` or whole ticks for long-running clocks. |
| `W-CORE-04` | Every glyph is parsed up front, although the atlas uses 224 characters. A large CJK font pays for tens of thousands of outlines. (`ttf_file.cpp:235-262`) | Parse lazily by glyph index. |
| `W-CORE-05` | One bad `loca` entry, or one bad cmap subtable, rejects the whole font even if never used. (`ttf_file.cpp:268-286`, `:590`) | Skip the bad entry. |
| `W-CORE-06` | `units_per_em` is accepted down to 1 (the spec says at least 16), so a hostile font can ask the rasterizer for a glyph millions of pixels wide. The `bad_alloc` gets past the `runtime_error` catches. (`ttf_file.cpp:151-158`, `font_atlas.cpp`) | Validate upem, and cap the glyph image size. |
| `W-CORE-07` | `mtllib a.mtl b.mtl` is read as one file name. (`obj_file.cpp:236`) | Split on whitespace. |
| `W-CORE-08` | Smoothing groups (`s`) are ignored, so a hard-edged OBJ without `vn` looks blobby, and a vertex whose triangles are all degenerate gets a zero normal and renders black. (`obj_file.cpp`) | Honour smoothing groups, and fall back to a face normal. |
| `W-CORE-09` | `CameraTimeline::record` rewrites the file in place, so a crash part-way loses the cinematic, and the write is checked before the file is flushed. (`camera_timeline.cpp:226-233`) | Write a temporary file and rename it, as `SettingsFile` does. |
| `W-CORE-10` | The atlas caches don't hash their constants: changing `PADDING`, the character range or the curve tolerance reuses a stale cache unless the version is bumped. (`font_atlas.cpp:228-236`, `sprite_atlas.cpp:292-298`) | Hash those constants into the fingerprint. |
| `W-CORE-11` | Zero segments or rings divide 0/0 and give NaN geometry. (`geometry.cpp:139`, `:145`, `:184`) | Require at least 3 segments and 2 rings. |
| `W-CORE-12` | `Ease::apply` passes NaN through `std::clamp`, so a NaN tween duration spreads. (`easing.cpp:41`) | Map non-finite values to 0 or 1. |
| `W-CORE-13` | `PARALLEL_EPSILON` is defined twice with different meanings. Internal linkage makes it build, but a unity build breaks. (`mathematics/aabb.cpp:6`, `mathematics/ray.cpp:6`) | Rename one. |
| `W-CORE-14` | `Blackboard::get`/`find` pointers dangle after `set()` on the same key. (`behaviour/blackboard.hpp:16`) | Document it. |
| `W-CORE-15` | A duplicate `newmtl` fails the whole MTL, and a second `PLTE` chunk appends to the palette. (`mtl_file.cpp:39-42`, `png_file.cpp:313`) | Warn and keep the first, or reject the second. |

## What is solid in the new code

- **The Vorbis decoder** was checked against the specification:
  - codeword assignment and overflow detection, both lookup types and `float32_unpack`;
  - floor 1 point decoding, neighbours, `render_line` and the step-2 logic;
  - all three residue types, including the type 2 interleave;
  - inverse coupling in all four sign cases;
  - window slopes for every long/short transition, the overlap-add alignment, and the end trim.
- **`OggReader`** checks every bound, handles packets laced across pages, and skips other streams.
- **WASAPI** opens at the mix rate in float stereo with automatic conversion, so devices that aren't stereo work. It fills by padding, and reverts MMCSS on exit.
- **The mixer** ramps volume changes across each buffer, interpolates the loop wrap to frame 0, restarts music without a gap and guards against empty tracks. It never issues id 0.
- **Fullscreen** follows the placement pattern correctly, including starting hidden. The `m_reported_*` change correctly catches resizes made between frames.
- **`SettingsFile`** parses without depending on the locale, rejects NaN and infinity, handles CRLF and comments, and replaces the file atomically on Windows.
- **The `Slider`** keeps dragging outside the window, ends cleanly on focus loss without a false change, and fires only on real changes.
- **`OptionsMenu`** can't be copied or moved, so its `this` captures are safe. The value column has a fixed width, so the panel never resizes while dragging.
- **Escape is routed correctly:** splash first, then a focused text field, then the menu.
