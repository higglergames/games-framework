# Code review on Windows: `0.0.1`

This review covers the `0.0.1` branch at `b6f0a87` ("Draw the splash screen at the window's current size"). That is three commits after the Mac review in `REVIEW_MAC.md` (`fc43f94`). Those commits added the audio (WASAPI, a WAV reader and a Vorbis decoder), the `Slider`, the options menu, `SettingsFile` and borderless fullscreen. Like the Mac review, it lists **improvements to the existing code only** and proposes no new features.

Line numbers refer to `b6f0a87`.

Every finding has an ID. Each starts with `W`, then the area, then a number.

| Area | Code |
| --- | --- |
| Input routing and UI | `UI` |
| Audio | `AUD` |
| Decoders, maths, timeline and behaviour tree | `CORE` |

## How it was checked

Unlike the Mac review, this one could build and run everything:

| Check | Result |
| --- | --- |
| Build with `/W4 /permissive-` (plus the off-by-default C4265, C4062 and C4826) | No real warnings. 3 C4265 notes on parser classes; they are harmless, because the base destructor is protected. |
| Corrupted files fed to the decoders. A Debug build with checked iterators, so every `std::vector`/`std::span` access is bounds-checked. Random byte flips, overwritten runs and truncation. | **No crash and no hang** in 1,500 Vorbis files (`music.ogg`), 800 fonts (`default.ttf`), 3,000 WAV files and 3,400 PNG files (the PNG chunk CRCs were recomputed after mutating, so the damage reached the decoder). |
| Tapping the real Alt key, then F10, with the game in front | **Confirmed: the game froze.** Since fixed. Frames stopped changing until the next key is pressed. A posted `WM_SYSKEYUP` doesn't trigger it; real input does. |
| Holding the options menu's Quit button, then losing focus | **Confirmed: the game quits.** Since fixed. |
| AddressSanitizer | Not run. Only the 32-bit ASan runtime is installed with Visual Studio 18, and the project builds x64. Installing the x64 "C++ AddressSanitizer" component would let it run. |

The fuzzing found no crashes, but it isn't proof. Several of the Vorbis findings below need inputs that random byte flips rarely produce, because they sit deep in the bit-packed setup header.

## Overall

The new code holds up well:

- The Vorbis decoder is correct on real files. It decodes the 184 s test track to exactly the length its last granule gives, and its IMDCT matches the direct formula to about 1e-14.
- Nothing crashed in thousands of damaged files.
- Fullscreen follows the standard `GetWindowPlacement`/`SetWindowPlacement` pattern.
- The new controls validate their styles.

The problems are the same kind the Mac review found, at the edges, such as unchecked header fields in a file format.

Of the Mac review, one item is fixed (the splash viewport), one is partly fixed, one isn't reproducible here, and the rest still stand. `main()` had grown to about 900 lines; it has since been split into classes in `code/game/`.

---

## 1. Input routing and UI

| ID | Problem | Fix |
| --- | --- | --- |
| `W-UI-10` | A label wider than its control draws outside it: a negative `space` moves centred and right-aligned text left of the control. (`label.cpp:20`) | Clamp `space` to at least 0. |
| `W-UI-11` | The text renderer uploads twice per frame while the menu is open: two `draw()` calls alternate the contents, so "same as last frame" always fails. Both go to offset 0 of one buffer, which stays correct but can stall. (`code/game/demo.cpp:244`, `:258`, `quad_batch.hpp:88-93`) | Draw all text once per frame, or upload the second batch at an offset. |

## 2. Audio

| ID | Problem | Fix |
| --- | --- | --- |
| `W-AUD-08` | The start of a stream isn't trimmed: the first audio page's granule is never compared with the frames decoded. A stream that says to skip leading samples plays them, and its end is over-trimmed. (`vorbis_decoder.cpp:264`, `:282`, `:292-294`) | Handle the first granule as libvorbisfile does. |
| `W-AUD-10` | No recovery when the output changes. On `AUDCLNT_E_DEVICE_INVALIDATED` the thread ends and the game is silent until restarted; a new default device isn't followed. The `ReleaseBuffer` result is ignored. (`platforms/audio_device.cpp:180-184`, `:224`) | Register an `IMMNotificationClient`, and reopen on either event. |
| `W-AUD-15` | The equal-power pan is 1 in the centre but √2 (+3 dB) hard left or right, so a full-volume sound panned all the way clips. (`audio.cpp:432`) | Scale it so the maximum is 1, or document it. |
| `W-AUD-16` | `stop`, `stop_sounds`, `stop_music` and replacing the music cut instantly, which clicks. (`audio.cpp`) | Fade out over about 5 ms. |
| `W-AUD-17` | A track's own volume can't change after it starts; only the music group volume can. (`audio.cpp`) | Let it change. |

## 3. Decoders, maths, timeline and behaviour tree

These are new findings.

| ID | Problem | Fix |
| --- | --- | --- |
| `W-CORE-07` | `mtllib a.mtl b.mtl` is read as one file name. (`obj_file.cpp:236`) | Split on whitespace. |
| `W-CORE-08` | Smoothing groups (`s`) are ignored, so a hard-edged OBJ without `vn` looks blobby, and a vertex whose triangles are all degenerate gets a zero normal and renders black. (`obj_file.cpp`) | Honour smoothing groups, and fall back to a face normal. |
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
