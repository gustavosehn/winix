# Properties

Properties are set with the variadic per-type edit functions and read back
with `wx_get_property`:

```c
wx_edit_rectangle("window", "opacity", 200);
wx_edit_rectangle("window", "borderradius", 12, 12, 4, 4);
wx_edit_rectangle("window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU,
                  (uint32_t)0x89B4FAFFU);
```

Floating-point properties (`scale`, `rotation`, outline angle) are passed as
`double`, following C variadic promotion rules.

| Property | Arguments | Applies to | Effect |
|---|---|---|---|
| `x`, `y` | `int` | all | Top-left position |
| `position` | `int` x, `int` y | all | Sets both coordinates in one edit (one dirty mark) |
| `width`, `height` | `int` ≥ 0 | all | Bounding box size |
| `depth` / `zindex` | `int` | all | Draw order (larger = more front) |
| `visible` | `int` (0/1) | all | Hidden elements are not drawn |
| `color` / `background-color` | `uint32_t` `0xRRGGBBAA` | all | Fill color (glyph color for text) |
| `thickness` | `int` | line | Line thickness in pixels |
| `borderradius` / `border-radius` | 4 × `int` px (TL, TR, BR, BL) | rectangle, image | Per-corner rounded corners, clamped to half the smaller side |
| `font-size` | `int` > 0 | text | Text size in pixels; re-measures the element |
| `text` | `const char*` | text | Replaces the string (read back with `wx_get_property` as `const char**`) |
| `image-width` / `image-height` | read-only `int` | image | Natural decoded size (`wx_get_property` only) |
| `opacity` | `int` 0–255 | all | Multiplies the color alpha |
| `overflow` | `WX_OVERFLOW_HIDDEN` / `WX_OVERFLOW_VISIBLE` | all | Hidden clips descendants to this element's bounds, following its border radius |
| `parent` | `const char*` name, or null to detach | all | Attaches under another element; child x/y become relative to it (read back as `const char**`) |
| `absolute-x` / `absolute-y` | read-only `int` | all | Computed screen position including all ancestors (`wx_get_property` only) |
| `gradient` | `double` angle degrees, `uint32_t` start, `uint32_t` end | rectangle, container, circle, triangle, hexagon, line | Linear gradient fill (0° = left→right, clockwise); individual `gradient-angle` / `gradient-color-start` / `gradient-color-end` also work |
| `box-shadow` | `int` offset_x, `int` offset_y, `int` blur ≥ 0, `int` spread, `uint32_t` color | rectangle, container | Soft shadow behind the element: layered rounded rectangles expanding by `spread`, shifted by the offset, with alpha falling off over `blur` pixels; individual `shadow-offset-x/y`, `shadow-blur`, `shadow-spread`, `shadow-color` also work |
| `origin` | `WX_ORIGIN_*` enum (0–8) | all | Fixed point for scale/rotation; transform rendering lands in Part 8 |
| `scale` | `double` > 0 | all | Stored now; applied in Part 8 |
| `rotation` | `double` degrees | all | Stored now; applied in Part 8 |
| `outline` | `int` thickness px, `double` angle degrees, `uint32_t` start, `uint32_t` end | rectangle | Gradient ring drawn outside the element, following the border radius |
| `outline-thickness` | `int` ≥ 0 | rectangle | Outline thickness only |
| `outline-angle` | `double` degrees | rectangle | Gradient angle (0° = left→right, clockwise) |
| `outline-color-start` / `outline-color-end` | `uint32_t` `0xRRGGBBAA` | rectangle | Gradient stops |
| `outline-offset` | `int` px (default 0) | rectangle | Gap between element border and outline |

Colors use `0xRRGGBBAA`. Reducing `opacity` multiplies the alpha the color
already has — it never replaces it.

## Planned properties

These return `WX_ERR_UNSUPPORTED` today and arrive in their own parts:
`draggable` and `resizable` with custom hitboxes and min/max size (Part 9),
backdrop blur (Part 7), keyframe animation (Part 8), and flex/grid layout
properties (Part 10).
