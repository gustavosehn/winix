# Contributing to Winix Engine

Thanks for helping build a fast bare-metal window engine. This document
describes how the project is put together and the rules every change must
follow.

## Building

```
make            # 32-bit: build/32/wx.o
make ARCH=64    # 64-bit experimental: build/64/wx.o
make clean
```

CMake and Kbuild users: see [Documentation/build.md](Documentation/build.md).

To test rendering end-to-end, boot the example OS:

```
cd examples/labels
make run
```

## Code rules (mandatory)

- **No comments in code.** The only text allowed at the top of every code
  file is exactly this license header:

  ```
  /*
   * Winix Engine - Copyright (C) 2026 Gustavo Sehn
   * SPDX-License-Identifier: GPL-3.0-or-later
   */
  ```

- **Everything in English**: code, identifiers and documentation.
- API prefix `wx_` on every public function (e.g. `wx_new_rectangle`).
- C++ core with an `extern "C"` API, freestanding: no exceptions, no RTTI,
  no heavy STL, no libc. Only freestanding C headers (`<stdint.h>`,
  `<stddef.h>`, `<stdarg.h>`) — the `i686-elf` toolchains ship without
  libstdc++ headers.
- Static pools only for elements/names (480 elements, 128-char names).
  Large buffers go through the OS callbacks from `wx_init`.
- Implement only what the current part asks for; the project is built in
  numbered parts (see Part status in `README.md`). After finishing a part,
  stop and let the maintainer commit before starting the next one.

## Pull requests

1. Match the style of the file you touch.
2. Build both targets (`make` and `make ARCH=64`) with no new warnings.
3. If you changed rendering, boot `examples/labels` on QEMU and check the
   result visually.
4. Keep commits focused; conventional prefixes (`feat:`, `fix:`, `docs:`,
   `chore:`) are used in this repository.

## Reporting bugs

Open an issue with your compiler, target architecture, and a minimal
`wx_new_*` sequence that reproduces the problem. Security issues follow
`SECURITY.md` instead — do not open a public issue for those.
