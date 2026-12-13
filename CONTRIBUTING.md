# Contributing

## Rules

- Everything in English: code, documentation and commit messages.
- No comments in code. Every own code file starts with exactly:

  ```
  /*
   * Winix Engine - Copyright (C) 2026 Gustavo Sehn
   * SPDX-License-Identifier: GPL-3.0-or-later
   */
  ```

- Public API prefix `wx_` for every public name.
- Freestanding only: no libc, no exceptions, no RTTI, no STL containers.
  Use only freestanding C headers (`<stdint.h>`, `<stddef.h>`, `<stdarg.h>`).
- Never crash on bad input. Missing names, duplicate names, a full pool,
  unknown properties and out-of-range values return a `wx_status` code or
  are ignored, as appropriate for the function.
- Keep the root `README.md` lean.

## Workflow

Work happens in focused stages. After finishing a stage, stop, report what
was done, and wait for the maintainer to test it on QEMU and commit before
starting the next stage.

## Build and test

```
make            # 32-bit build/32/wx.o
make ARCH=64    # 64-bit build/64/wx.o
make clean      # required after changing any header (no dependency tracking)
cd examples/labels && make run   # QEMU visual test
```

Always build both architectures after code changes. If rendering changed,
boot the example on QEMU and check the screen.
