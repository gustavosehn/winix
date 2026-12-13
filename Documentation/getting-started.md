# Getting started

## Build the engine

From the repository root:

```
make            # 32-bit wx.o (i686-elf)
make ARCH=64    # 64-bit wx.o (host g++)
```

Both produce a single relocatable `wx.o` that the operating system links
into its final binary. There is no other build step.

## Minimal host program

```c
#include <stdint.h>
#include <stddef.h>
#include "wx.h"

static void *alloc_fn(size_t size) { return malloc(size); }
static void free_fn(void *ptr) { free(ptr); }
static void read_fn(const char *path, void **out_data, size_t *out_size)
{
    (void)path;
    *out_data = 0;
    *out_size = 0;
}
static void flush_fn(const uint32_t *pixels, int width, int height, int stride, int x, int y, int dirty_width, int dirty_height)
{
    (void)pixels; (void)width; (void)height; (void)stride;
    (void)x; (void)y; (void)dirty_width; (void)dirty_height;
}

int main(void)
{
    wx_init_config_t config;
    config.width = 640;
    config.height = 480;
    config.alloc = alloc_fn;
    config.free_fn = free_fn;
    config.read_file = read_fn;
    config.flush = flush_fn;
    if (wx_init(&config) != WX_OK) {
        return 1;
    }
    wx_new_rectangle("panel", 10, 10, 200, 100, 1, 0x23234DFFU);
    wx_edit_rectangle("panel", "borderradius", 12, 12, 12, 12);
    wx_tick(0);
    wx_shutdown();
    return 0;
}
```

Colors are `uint32_t` values in `0xRRGGBBAA` order. Call `wx_tick` once per
frame with the current time in milliseconds; rendering and flushing happen
inside the tick.

## Run the bare-metal example

```
cd examples/labels
make run
```

This builds a small multiboot mini OS and boots it on QEMU
(`qemu-system-i386 -vga std`).
