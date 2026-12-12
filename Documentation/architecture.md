# Architecture

## Layers

- `api/c/wx.h`, `api/cpp/wx.hpp` — the public API. Everything user code
  includes; all names carry the `wx_` prefix.
- `material/` — one module per element type (`rectangle`, `circle`,
  `triangle`, `hexagon`, `text`, `image`, `scroller`), each exposing its
  `wx_new_*` / `wx_edit_*` / `wx_remove_*` triple.
- `core/properties/` — the property dispatcher behind every `wx_edit_*` and
  `wx_get_property`.
- `core/backend/` — the rasterizer: pixel blending, shape fills, rounded
  rectangles and outline rings, with analytic signed-distance antialiasing
  (no supersampling). `gradient/` holds the linear-gradient evaluation,
  `shadow/` the layered box-shadow drawing; the remaining subfolders
  reserve later backends (blur, overflow, inherited, scroller).
- `core/wx_core.*` — the static element pool and render orchestration.
- `compositor/` — one `wx_tick` per frame: snapshots the `globals.h` input
  state, then renders and flushes.

## Rendering model

The engine is a retained-mode scene of at most 480 named elements in static
pools — no heap allocation for elements or names. Large buffers (the
backbuffer today; decoded images and fonts later) come from the OS
`alloc`/`free` callbacks given to `wx_init`.

Each tick, elements are drawn into the backbuffer sorted by depth (creation
order breaks ties), clipped to the union of everything that changed since
the last frame. When nothing is dirty, nothing is redrawn and `flush` is not
called. The OS copies only the reported dirty rectangle to the real
framebuffer in ARGB8888.

## Optimization rules

- No SIMD; scalar integer math in the rasterizer (own sine/cosine series for
  outline gradients instead of libm calls).
- Dirty-rectangle-only redraw and flush.
- Cached results for expensive effects: the backdrop blur snapshot is
  recalculated every 2 seconds and only cropped per frame (Part 7).
- Static pools keep cache behavior predictable on weak CPUs; target 60 FPS.
