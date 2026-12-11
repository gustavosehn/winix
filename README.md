# Winix Engine

Bare-metal graphics and window engine in C++ with a C-compatible API,
written to run smoothly on very weak computers. No libc, no SIMD, no heap
for elements — just scalar code, static pools and dirty rectangles.

![Winix Engine labels example running bare-metal on QEMU](examples/labels.png)

## Quick start

```c
wx_init_config_t config = { 1024, 768, os_alloc, os_free, os_read_file, os_flush };
wx_init(&config);

wx_new_rectangle("window", 100, 100, 320, 200, 1, 0x1E1E2EFFU);
wx_edit_rectangle("window", "borderradius", 12, 12, 12, 12);
wx_edit_rectangle("window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU,
                  (uint32_t)0x89B4FAFFU);

while (1) {
    mouse_x = os_mouse_x();
    mouse_y = os_mouse_y();
    wx_tick(os_now_ms());
}
```

## Build

```
make            # build/32/wx.o via ld -r (i686-elf)
make ARCH=64    # build/64/wx.o (experimental)
```

CMake, Kbuild and Kconfig are supported too — see
[Documentation/build.md](Documentation/build.md). The OS links the resulting
`wx.o` into its final binary; there is no other build step.

## Highlights

- Elements by name: `wx_new_rectangle`, `wx_edit_rectangle`,
  `wx_remove_rectangle` (and matching functions per element type)
- Up to 480 elements, 128-character names, static pools, zero malloc
- Backbuffer rendering with dirty-rectangle flush callbacks (ARGB8888)
- Border radius per corner, opacity, gradient outline with angle in degrees
- Input through `globals.h` variables written by the OS drivers
- Extensible backend: antialiasing, blur, shadow, overflow, inherited
  parent/child positioning, gradients

## Documentation

Start at [Documentation/README.md](Documentation/README.md). Quick answers
are in the [FAQ](FAQ.md).

## Example

`examples/labels` is a bootable bare-metal mini OS that uses the engine:

```
cd examples/labels
make run
```

## Project status

- [x] Part 1 — project structure
- [x] Part 2 — core files, simple shape rendering, build systems (`ld -r` giant `.o`)
- [x] Part 3 — element properties (except draggable/resizable) + documentation
- [ ] Part 4 — images (SVG/PNG/JPG) and text with custom TTF fonts
- [ ] Part 5 — containers, parent/child inherited positioning, overflow hidden clipping
- [ ] Part 6 — gradients and box shadow
- [ ] Part 7 — blur and backdrop blur
- [ ] Part 8 — keyframe animations with CSS easings and origin-center compensation
- [ ] Part 9 — compositor: mouse/keyboard listeners, draggable and resizable hitboxes
- [ ] Part 10 — flex/grid layout
- [ ] Part 11 — scroller, textbox/textarea (selection, Ctrl+C/V) and textshell terminals

## License

GNU GPL v3 or later. Copyright (C) 2026 Gustavo Sehn. See [LICENSE](LICENSE).
