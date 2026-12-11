# Elements

Every element is created inside its bounding box `(x, y, width, height)`,
has a `depth`, and is identified by a globally unique name.

## Limits

- At most **480 elements** exist at the same time.
- Names are strings of at most **128 characters** (127 + terminator).
- After `wx_remove_*`, the name is free again and the slot returns to the pool.
- Creating a duplicate name is silently ignored.

## Rectangle

Axis-aligned rectangle. It is the element that supports `borderradius` and
`outline` rendering today.

## Circle

An ellipse inscribed in the bounding box. When `width == height` it is a
perfect circle; a circle is equivalently a rectangle with full border radius.

## Triangle

Vertices at the top-middle, bottom-left and bottom-right of the bounding box.

## Hexagon

Flat-top hexagon inscribed in the bounding box.

## Line

Drawn from the bounding box's top-left corner to its bottom-right corner,
with the given `thickness` in pixels (treated as 1 when not positive).

## Image

Created with a file path: `wx_new_image(name, x, y, width, height, depth,
path)`. The OS reads the file through the `read_file` callback from
`wx_init` and Winix decodes it (PNG/JPG via `stb_image`, SVG via `nanosvg`),
then frees the raw bytes and keeps its own decoded copy. The image is
scaled to the element bounding box; `borderradius` clips its corners and
`opacity` fades it. SVG files are detected by the `.svg` path suffix.

## Text

Created with a font file: `wx_new_text(name, x, y, depth, font_path,
font_size, color_rgba, text)`. The font is a `.ttf` file read through the
same `read_file` callback and rasterized with `stb_truetype`; the raw font
bytes stay owned by the element until removal. The bounding box is measured
from the font metrics: `height` equals `font_size`, and `width` is the
advance sum including kerning. The `font-size` and `text` properties can be
changed later with `wx_edit_text`. Text is single-line; multi-line
textbox/textarea elements arrive in Part 11.

## Depth

Elements are drawn back to front sorted by `depth`: the larger the depth, the
closer to the front. Elements with equal depth keep creation order.

## Removal

`wx_remove_rectangle("name")` and the matching per-type functions destroy the
element and mark its area dirty, so the next tick repaints what was behind it.
Removing a missing name returns `WX_ERR_NOT_FOUND` and does nothing.
