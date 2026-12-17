# AGENTS.md

Instructions for any AI coding in this repository. Human contributors:
`CONTRIBUTING.md` has the same rules in prose.

## Project

Winix Engine: a bare-metal graphics/window engine in C++ with a
C-compatible API, written to run smoothly on very weak computers. The host
OS provides drivers, framebuffer and allocators; Winix provides elements,
properties, rendering and compositing.

The current codebase is a from-scratch rebuild. Implement in focused
stages and stop after each one for the maintainer to test on QEMU and
commit.

Feature status:

- [x] Project structure
- [x] Core engine, basic shapes, build systems (Makefile/CMake/Kbuild/Kconfig
      producing one giant `wx.o` via `ld -r`)
- [x] Properties (except drag/resize behaviour) + Documentation, FAQ,
      CONTRIBUTING, AGENTS, CLAUDE, README, SECURITY
- [x] Images (PNG/JPG/SVG) and text with custom `.ttf` fonts
- [x] Containers, parent/child inherited positioning, overflow clipping
- [x] Gradients, box shadow, antialiasing refinement
- [ ] Blur and backdrop blur
- [ ] Keyframe animations
- [x] Compositor input listeners, draggable/resizable
- [ ] Flex/grid layout
- [ ] Scroller, textbox/textarea, `textshell`

## Hard rules

- **No comments in code.** Every own code file starts with exactly:

  ```
  /*
   * Winix Engine - Copyright (C) 2026 Gustavo Sehn
   * SPDX-License-Identifier: GPL-3.0-or-later
   ```

- **Everything in English** — code, docs, commit messages.
- Do not put stage labels in commit messages or repository files;
  they belong only to the working conversation.
- Public API prefix `wx_` (e.g. `wx_new_rectangle`, `wx_edit_rectangle`).
- Implement only what the current stage asks. Do not pre-implement later
  features beyond storing values whose rendering belongs to them.
- Never crash on bad input: missing names, duplicate names, full pool,
  unknown properties and out-of-range values return/ignore via `wx_status`
  codes (`WX_OK`, `WX_ERR_INVALID_ARGUMENT`, `WX_ERR_NOT_FOUND`,
  `WX_ERR_FULL`, `WX_ERR_NOT_INITIALIZED`, `WX_ERR_UNSUPPORTED`).
  `wx_new_*` functions return nothing; edit/remove/get return `int`.

## Locked design decisions

- Language: C++ core, `extern "C"` public API, freestanding
  (`-fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib`).
  The maintainer's `i686-elf-g++` is built `--without-headers` (no
  libstdc++), so use only freestanding C headers: `<stdint.h>`,
  `<stdarg.h>`, `<stddef.h>`. No STL containers.
- Targets: x86 32-bit primary (`i686-elf`), x86_64 experimental.
- Memory: static pool — 480 elements, 128-char names, zero malloc for
  elements. OS `alloc`/`free` callbacks (given to `wx_init`) only for
  large buffers (backbuffer, decoded images/fonts).
- Rendering: internal ARGB8888 backbuffer + OS flush callback receiving
  changed rectangles only.
- Colors: `uint32_t` `0xRRGGBBAA`. `opacity` multiplies existing alpha.
- Time: `wx_tick(uint32_t now_ms)` once per frame.
- Input: OS drivers write `compositor/globals.h` variables every frame
  (`mouse_x/y`, `mouse_*_pressed/_down/_released`, `key_<k>_pressed/_down/
  _released` for 84 keys). Winix only reads them.
- Files: user passes a path; OS reads it via the `wx_init` `read_file`
  callback and returns raw bytes; Winix decodes (vendored `stb_image`
  PNG/JPG, `nanosvg` SVG, `stb_truetype` TTF, credits in `LICENSES/`) and
  frees the raw buffer through the OS `free` callback right after
  decoding. Never `fopen`/libc.

## Box shadow (planned rendering)

- The shadow is a blurred rectangle stored as a nine-slice.
- Every frame, if shadow parameters changed (shadow radius, color, or the
  element's border radius), regenerate the slice, at most twice per second.
- Changing only width/height stretches the slice middle instead of
  regenerating it. Moving the element only moves where the shadow is
  drawn, always behind the element.

## Backdrop blur (planned rendering)

- New API: `wx_backdrop_blur_depth(depth, strength)` generates one global
  backdrop-blur image containing only elements below the chosen depth, at
  the chosen strength. Every element using backdrop blur with that same
  strength draws from this image, showing only the part behind itself.
- If an element requests a strength that no API call has generated, the
  engine generates it at depth 0.
- Calling the API again with an existing strength replaces its image.
- At most 16 strengths may exist at once. Past the limit the API returns
  a status code and an element asking for a new strength draws no
  backdrop. Invalid depth or strength returns a status code, never a crash.
- Glass over glass does not blur the glass below.
- Capture everything below the element, downscale preserving aspect ratio
  by an integer divisor so the largest side lands between 400 and 700
  pixels (bigger sources get a bigger divisor; largest side under 400 is
  not reduced). Gaussian-blur the reduced image once, at most every
  3 seconds; the work may be skipped when nothing below changed and may
  be split across frames.
- The blurred image stays in screen space and never moves. Each frame,
  inside dirty regions only, the element draws the part of the blurred
  image under its own rectangle, upscaled with fixed-point bilinear
  interpolation and clipped by its rounded shape. Moving the element only
  changes the sampled offset.
- Low quality is acceptable. No `float`/`double` in per-pixel loops; use
  fixed-point integers.

## Layout map

- `api/c/wx.h`, `api/cpp/wx.hpp` — public API (only headers users need,
  plus `compositor/globals.h`)
- `material/<type>/` — per-element creation/edit/remove wrappers
- `core/wx_core.*` — element pool, lookup, render orchestration
- `core/properties/wx_properties.cpp` — edit/get property dispatcher
- `core/backend/` — rasterizer and effect backends
- `compositor/` — `wx_init`/`wx_tick`/`wx_shutdown`, input snapshot
- `animations/`, `layout/` — animations and layout work
- `examples/labels/` — bootable bare-metal mini OS used to verify rendering
  on QEMU (`make run`, screendump via the QEMU monitor). Note: QEMU
  `-kernel` multiboot has no VBE video setup — the example falls back to
  Bochs stdvga when the bootloader provides no framebuffer, and the
  multiboot entry must be set in the header `entry_addr` field (0x100030)
  because QEMU honors it over the ELF entry when bit 16 is set.

## Build & verify

```
make                 # 32-bit wx.o (i686-elf)
make ARCH=64         # 64-bit wx.o (host g++, experimental)
make clean
cd examples/labels && make run   # QEMU visual test
```

Always build both architectures after code changes. If rendering changed,
screendump the example on QEMU and check pixels programmatically.
