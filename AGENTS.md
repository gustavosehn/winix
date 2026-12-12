# AGENTS.md

Instructions for any AI coding in this repository. Human contributors:
`CONTRIBUTING.md` has the same rules in prose.

## Project

Winix Engine: a bare-metal graphics/window engine in C++ with a
C-compatible API, optimized to the extreme for weak CPUs (target 60 FPS,
no SIMD). The host OS provides drivers, framebuffer and allocators; Winix
provides elements, properties, rendering and compositing.

Parts are implemented strictly in order. **After finishing a part, stop,
report, and wait for the maintainer to commit before starting the next.**

- [x] Part 1 — file structure
- [x] Part 2 — core files, simple geometric rendering, build systems
      (Makefile/CMake/Kbuild generating one giant `wx.o` via `ld -r`)
- [x] Part 3 — properties (except draggable/resizable and related) +
      Documentation, FAQ, CONTRIBUTING, AGENTS, CLAUDE, README, SECURITY
- [x] Part 4 — images (SVG/PNG/JPG) and text with custom `.ttf` fonts
- [x] Part 5 — containers, parent/child inherited positioning (children
      x/y relative to parent by default), overflow hidden
- [x] Part 6 — gradients and box shadow (plus analytic SDF antialiasing,
      no supersampling, no libm dependency in the rasterizer)
- [ ] Part 7 — blur and backdrop blur (cached: blur every 2s or on dirty
      background, crop at 20 FPS)
- [ ] Part 8 — keyframe animations (CSS easings only), child inheritance,
      origin-center compensation (draw-time offset only; x/y never change)
- [ ] Part 9 — compositor: mouse/keyboard listeners over `globals.h` state,
      draggable/resizable with 8 customizable hitboxes and min/max size
- [ ] Part 10 — flex/grid layout (CSS-like subset: basic flex + simple grid)
- [ ] Part 11 — scroller; textbox/textarea (text selection, Ctrl+C/Ctrl+V);
      `textshell` (terminal grid of selectable cells even when empty, thick
      caret, copy/paste, prompt input shown only when the app calls the API)

## Hard rules

- **No comments in code.** Every code file starts with exactly:

  ```
  /*
   * Winix Engine - Copyright (C) 2026 Gustavo Sehn
   * SPDX-License-Identifier: GPL-3.0-or-later
   */

  ```

- **Everything in English** — code, docs, commit messages.
- Public API prefix `wx_` (e.g. `wx_new_rectangle`, `wx_edit_rectangle`,
  `wx_remove_rectangle`, `wx_new_keyframe` in Part 8).
- Implement only what the current part asks. Do not pre-implement later
  parts beyond storing values whose rendering belongs to them.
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
  `<stddef.h>`, `<stdarg.h>`. No STL containers, no libm calls (own
  sin/cos series already exist in the rasterizer).
- Targets: x86 32-bit primary (`i686-elf`), x86_64 experimental.
- Memory: static pools — 480 elements, 128-char names, zero malloc for
  elements. OS `alloc`/`free` callbacks (given to `wx_init`) only for
  large buffers (backbuffer, decoded images/fonts).
- Rendering: internal ARGB8888 backbuffer + OS flush callback receiving
  dirty rectangles only. Never redraw the whole screen per frame when
  nothing changed.
- Colors: `uint32_t` `0xRRGGBBAA`. `opacity` multiplies existing alpha.
- Time: `wx_tick(uint32_t now_ms)` once per frame does input snapshot,
  animation progress, render and flush.
- Input: OS drivers write `compositor/globals.h` variables every frame
  (`mouse_x/y`, `mouse_*_pressed/_down/_released`, `key_<k>_pressed/_down/
  _released` for 84 keys). Winix only reads them.
- Files (Part 4): user passes a path; OS reads it via the `wx_init`
  `read_file` callback and returns raw bytes; Winix decodes (vendored
  `stb_image` PNG/JPG, `nanosvg` SVG, `stb_truetype` TTF, credits in
  licenses) and frees the raw buffer through the OS `free` callback right
  after decoding. Never `fopen`/libc.
- Outline (Part 3, done): drawn outside the element following border
  radius; thickness px, offset px, gradient angle in degrees
  (0° = left→right, clockwise), 2 RGBA stops.

## Layout map

- `api/c/wx.h`, `api/cpp/wx.hpp` — public API (only headers users need,
  plus `compositor/globals.h`)
- `material/<type>/` — per-element creation/edit/remove wrappers
- `core/wx_core.*` — element pool, lookup, render orchestration, sorted
  by depth, dirty-union clipping
- `core/properties/wx_properties.cpp` — edit/get property dispatcher
- `core/backend/` — rasterizer now; later antialiasing/blur/shadow/
  overflow/inherited/gradient backends in their subfolders
- `compositor/` — `wx_init`/`wx_tick`/`wx_shutdown`, input snapshot
- `animations/`, `layout/` — Parts 8 and 10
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
