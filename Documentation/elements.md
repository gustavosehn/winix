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

## Depth

Elements are drawn back to front sorted by `depth`: the larger the depth, the
closer to the front. Elements with equal depth keep creation order.

## Removal

`wx_remove_rectangle("name")` and the matching per-type functions destroy the
element and mark its area dirty, so the next tick repaints what was behind it.
Removing a missing name returns `WX_ERR_NOT_FOUND` and does nothing.
