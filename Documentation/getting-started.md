# Getting Started

## Requirements

- A bare-metal x86 OS (32-bit primary target; 64-bit is experimental)
- `i686-elf-g++` / `i686-elf-ld` (or any compiler with `-ffreestanding`)
- `make` or `cmake`

## Initialize

The operating system owns the real framebuffer. Winix renders into an
internal backbuffer (allocated through your `alloc` callback) and calls your
`flush` callback with the dirty rectangle each frame, so you only copy what
changed.

```c
#include "wx.h"
#include "globals.h"

static void flush(const uint32_t *pixels, int width, int height, int stride,
                  int x, int y, int dirty_width, int dirty_height)
{
    for (int row = 0; row < dirty_height; row++) {
        uint32_t *dst = framebuffer + (y + row) * stride + x;
        const uint32_t *src = pixels + (y + row) * stride + x;
        for (int col = 0; col < dirty_width; col++) {
            dst[col] = src[col];
        }
    }
}

wx_init_config_t config;
config.width = 1024;
config.height = 768;
config.alloc = os_alloc;
config.free_fn = os_free;
config.read_file = os_read_file;
config.flush = flush;
wx_init(&config);
```

## Draw something

Elements are identified by name. Creation functions return nothing; edit and
remove functions return a status code.

```c
wx_new_rectangle("window", 100, 100, 320, 200, 1, 0x1E1E2EFFU);
wx_edit_rectangle("window", "borderradius", 12, 12, 12, 12);
wx_edit_rectangle("window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU,
                  (uint32_t)0x89B4FAFFU);
```

Colors are `uint32_t` values in `0xRRGGBBAA` format.

## Main loop

Write the input state from your drivers into the `globals.h` variables, then
call `wx_tick` once per frame with a millisecond timestamp. Winix reads the
input, processes pending work, renders only dirty regions and flushes them.

```c
while (1) {
    mouse_x = os_mouse_x();
    mouse_y = os_mouse_y();
    mouse_left_down = os_mouse_left_down();
    wx_tick(os_now_ms());
}
```

## Run the included example

`examples/labels` is a complete bare-metal mini OS that uses the engine:

```
cd examples/labels
make run
```

See the [API Reference](api.md) and [Properties](properties.md) pages next.
