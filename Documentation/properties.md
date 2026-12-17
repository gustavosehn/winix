# Properties

Properties are set with `wx_edit_<type>(name, property, ...)` and read with
`wx_get_property(name, property, out)`. Unknown property names return
`WX_ERR_UNSUPPORTED`.

## Active now

| Property | Arguments | Notes |
| --- | --- | --- |
| `x`, `y` | `int` | Position. |
| `position` | `int, int` | X and Y together. |
| `width`, `height` | `int >= 0` | Negative values are rejected. |
| `depth` / `zindex` | `int` | Draw order key. |
| `color` | `uint32_t` in `0xRRGGBBAA` | Base color. |
| `opacity` | `int` | Clamped to `0..255`; multiplies existing alpha. |
| `borderradius` | `int, int, int, int` | Top-left, top-right, bottom-right, bottom-left. Negatives clamp to 0. |
| `thickness` | `int >= 0` | Line thickness. |
| `overflow` | `WX_OVERFLOW_HIDDEN` or `WX_OVERFLOW_VISIBLE` | Clips descendants (including rounded corners) when set to hidden. |
| `origin` | `int 0..8` (`wx_origin`) | Stored now. |
| `scale` | `double > 0` | Stored now. |
| `rotation` | `double` (degrees) | Stored now. |
| `outline` | `int thickness, double angle, uint32_t start, uint32_t end` | Drawn outside rectangles/containers, following the border radius. Angle is in degrees, `0` pointing left-to-right and increasing clockwise. |
| `outline-offset` | `int` | Gap between element and outline. |
| `gradient` | `double angle, uint32_t start, uint32_t end` | Linear fill gradient. |
| `shadow` | `int offset_x, int offset_y, int blur, int spread, uint32_t color` | Box shadow behind rectangles/containers. The blurred slice is regenerated at most twice per second when blur, color or border radius change; resizing only stretches it. |
| `blur` | `int >= 0` | Stored now. |
| `backdrop-blur` | `int >= 0` | Stored now. |
| `font-size` | `int > 0` | Stored now. |
| `text` | `const char *` | Text elements only. |
| `parent` | `const char *` name, or `NULL` to detach | Sets the parent element. Cycles are rejected. |
| `absolute-x`, `absolute-y` | `int` | Sets the position in screen coordinates, accounting for the parent chain. As getters they report the absolute position. |

## Getters

`wx_get_property` accepts the same names for single-value properties
(`x`, `y`, `width`, `height`, `depth`, `opacity`, `thickness`, `overflow`,
`origin`, `font-size`, `blur`, `backdrop-blur`, `draggable`, `resizable`)
writing an `int`, `scale`, `rotation` and the angle properties writing a
`double`, color properties (`color`, `outline-start`, `outline-end`,
`gradient-start`, `gradient-end`, `shadow-color`) writing a `uint32_t`,
`borderradius` writing `int[4]`, and `text` writing a `const char *`.


## Reserved for later work

These names are recognized but currently return `WX_ERR_UNSUPPORTED` when
edited:

- `draggable`, `resizable`
- `drag-hitbox`, `resize-hitbox`, `resize-corner-hitbox`
- `min-width`, `min-height`, `max-width`, `max-height`
