# API Reference

All public functions use the `wx_` prefix and are declared in `api/c/wx.h`
(included automatically by `api/cpp/wx.hpp`).

## Lifecycle

| Function | Description |
|---|---|
| `int wx_init(const wx_init_config_t *config)` | Initialize pools, allocate the backbuffer, register callbacks |
| `int wx_tick(uint32_t now_ms)` | Read input globals, render dirty regions, flush — call once per frame |
| `void wx_shutdown(void)` | Free the backbuffer and clear all elements |
| `int wx_get_screen_width(void)` | Backbuffer width in pixels |
| `int wx_get_screen_height(void)` | Backbuffer height in pixels |

`wx_init_config_t` fields: `width`, `height`, `alloc`, `free_fn`,
`read_file`, `flush`. The `flush` callback receives the backbuffer pointer,
its dimensions and stride, and the dirty rectangle `(x, y, dirty_width,
dirty_height)` in ARGB8888 pixels. `read_file` is used in Part 4 to load
images and fonts; the OS reads the file and returns the raw bytes.

## Elements

Creation functions return nothing — the name is the handle. If the name is
invalid, duplicated, or the 480-element pool is full, creation is silently
ignored. Edit and remove return a status code and never crash.

| Element | Create | Edit | Remove |
|---|---|---|---|
| Rectangle | `wx_new_rectangle` | `wx_edit_rectangle` | `wx_remove_rectangle` |
| Circle | `wx_new_circle` | `wx_edit_circle` | `wx_remove_circle` |
| Triangle | `wx_new_triangle` | `wx_edit_triangle` | `wx_remove_triangle` |
| Hexagon | `wx_new_hexagon` | `wx_edit_hexagon` | `wx_remove_hexagon` |
| Line | `wx_new_line` | `wx_edit_line` | `wx_remove_line` |
| Image | `wx_new_image` | `wx_edit_image` | `wx_remove_image` |
| Text | `wx_new_text` | `wx_edit_text` | `wx_remove_text` |
| Container | `wx_new_container` | `wx_edit_container` | `wx_remove_container` |

Images take a file `path` instead of a color:
`wx_new_image(name, x, y, width, height, depth, path)` (PNG/JPG/SVG).
Text takes a font path, a size and the string:
`wx_new_text(name, x, y, depth, font_path, font_size, color_rgba, text)`.

Shapes take `(name, x, y, width, height, depth, color_rgba)`; lines also
take a `thickness` before the color. See [Elements](elements.md) and
[Properties](properties.md).

## Properties

```c
int wx_edit_rectangle(const char *name, const char *property, ...);
int wx_get_property(const char *name, const char *property, void *out_value);
```

`wx_get_property` writes the current value into `out_value`: `int*` for
integer properties, `uint32_t*` for colors, `double*` for
`scale`/`rotation`/`outline-angle`, and `int[4]` for `borderradius`.

## Status codes

| Code | Meaning |
|---|---|
| `WX_OK` | Success |
| `WX_ERR_INVALID_ARGUMENT` | Bad value (negative size, opacity out of range, …) |
| `WX_ERR_NOT_FOUND` | No element with that name (or wrong element type) |
| `WX_ERR_FULL` | Element pool exhausted |
| `WX_ERR_NOT_INITIALIZED` | `wx_init` was not called |
| `WX_ERR_UNSUPPORTED` | Unknown property, or feature from a later part |
