# Elements

Every element has a unique name (up to 128 characters), a position, a size,
a depth used for draw order, and a color. At most 480 elements can exist at
the same time.

## Shapes

Created and drawn today:

- **Rectangle** — `wx_new_rectangle(name, x, y, width, height, depth, color_rgba)`
- **Circle** — `wx_new_circle(...)`, drawn as an ellipse fitting the box.
- **Triangle** — `wx_new_triangle(...)`, apex at the top-center of the box.
- **Hexagon** — `wx_new_hexagon(...)`, pointy top and bottom.
- **Line** — `wx_new_line(name, x, y, width, height, depth, thickness, color_rgba)`,
  drawn from `(x, y)` to `(x + width, y + height)`.

## Container

`wx_new_container(name, x, y, width, height, depth, color_rgba)` behaves
like a rectangle for drawing and can parent other elements. See
[properties.md](properties.md).

## Image

`wx_new_image(name, x, y, width, height, depth, path)` loads the file
through the host `read_file` callback and decodes PNG, JPG or SVG into the
element's pixel buffer. The decoded image is scaled to the element box
when drawn.

## Text

`wx_new_text(name, x, y, depth, font_path, font_size, color_rgba, text)`
loads the TTF font through the host `read_file` callback and draws the
string (UTF-8, with kerning). The element box is measured from the glyph
advances, so text elements do not need a width or height at creation.

## Editing and removing

For every type there are `wx_edit_<type>(name, property, ...)` and
`wx_remove_<type>(name)` functions. Editing an element through the wrong
type function returns `WX_ERR_INVALID_ARGUMENT`; a missing name returns
`WX_ERR_NOT_FOUND`.
