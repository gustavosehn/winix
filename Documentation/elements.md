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
like a rectangle for drawing. Hierarchy (parents and inherited positions)
is not active yet; see [properties.md](properties.md).

## Image

`wx_new_image(name, x, y, width, height, depth, path)` creates the element
and stores its path. Decoding PNG/JPG/SVG is not active yet.

## Text

`wx_new_text(name, x, y, depth, font_path, font_size, color_rgba, text)`
creates the element and stores the font path, string and font size.
Drawing text with TTF fonts is not active yet.

## Editing and removing

For every type there are `wx_edit_<type>(name, property, ...)` and
`wx_remove_<type>(name)` functions. Editing an element through the wrong
type function returns `WX_ERR_INVALID_ARGUMENT`; a missing name returns
`WX_ERR_NOT_FOUND`.
