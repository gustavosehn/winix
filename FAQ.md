# Winix Engine — FAQ

## What is Winix Engine?

A bare-metal graphics/window engine in C++ with a C-compatible API, built to
run at 60 FPS on very weak computers. It renders shapes, windows and effects
into a backbuffer and hands dirty rectangles to the OS through a flush
callback.

## Which architectures are supported?

x86 32-bit is the primary target (`i686-elf`). x86_64 works but is
experimental and may still show bugs.

## How much memory does it use?

Elements and names live in static internal pools (480 elements, names up to
128 characters) — zero malloc. Large buffers (backbuffer now, decoded
images/fonts later) are allocated through the OS callbacks given to
`wx_init`.

## How does a frame work?

The OS writes input state into the `globals.h` variables from its drivers
and calls `wx_tick(now_ms)` once per frame. Winix renders only what changed
and calls the flush callback with the dirty rectangle. It never needs to
redraw the whole screen.

## How are elements identified?

By name string. `wx_new_rectangle("juninho", ...)` returns nothing; that
same name is used in every later call. `wx_remove_rectangle("juninho")`
removes it and frees the name and slot. At most 480 elements can exist at
once.

## What return values do functions give?

Creation functions return nothing and silently ignore duplicates or a full
pool. Edit/remove/get operations return an `int` status code (`WX_OK`,
`WX_ERR_NOT_FOUND`, …) and never crash on a missing name.

## Which geometric shapes exist?

Rectangle, circle, line, triangle and hexagon. A circle is an ellipse
inscribed in its bounding box — equivalently, a rectangle with full border
radius.

## How does border radius work?

Per corner, in pixels: `wx_edit_rectangle("x", "borderradius", tl, tr, br,
bl)`. Values are clamped to half the smaller side of the element.

## How do colors and opacity work?

Colors are `0xRRGGBBAA`. `opacity` (0–255) multiplies the alpha the color
already has; lowering opacity adds transparency on top of it.

## What is the outline property?

A gradient ring drawn outside the element, following its border radius:
thickness in pixels, offset in pixels, a gradient angle in degrees (0° =
left to right, clockwise), and two RGBA stops (start and end).

```c
wx_edit_rectangle("window", "outline", 3, 45.0, (uint32_t)0xF38BA8FFU,
                  (uint32_t)0x89B4FAFFU);
wx_edit_rectangle("window", "outline-offset", 2);
```

## How does depth work?

Draw order: the larger the `depth`, the closer to the front. Ties keep
creation order.

## How will images and fonts work? (Part 4)

The user passes a path (e.g. `"../fonts/JetBrainsMono.ttf"`); the OS reads
the file through the `read_file` callback given to `wx_init` and returns the
raw bytes. Decoders (PNG/JPG via `stb_image`, SVG via `nanosvg`, TTF via
`stb_truetype`) are vendored open-source code inside Winix, with license
credits kept. Winix itself never calls `fopen` or libc file APIs.

## How do animations get their timing? (Part 8)

The OS passes a millisecond timestamp to `wx_tick`; the engine derives
elapsed time, FPS and progress from it. Keyframes follow the CSS easing
functions (no custom easings). A keyframe can inherit into children, and an
"origin center" option animates scale/rotation around the center without
moving the element: each frame the engine adds a compensation offset only
at draw time — `x`/`y` always keep the top-left position, so stopping an
animation never makes the element jump.

## How will draggable/resizable hitboxes work? (Part 9)

`draggable` uses a customizable hitbox (default: the top 30px strip of the
element; width, height and offsets configurable via the API), so a topbar
child can be the drag handle of its parent window. `resizable` has 8
hitboxes (4 edges + 4 corners), each customizable, honoring min/max
width/height.

## How will backdrop blur work? (Part 7)

The engine copies the screen behind the element, blurs that copy, caches
the blurred result and re-blurs every 2 seconds (or when the background
changes). At 20 times per second it only crops the cached blur behind the
element — the blur itself never runs per frame.

## Which events does the engine offer? (Part 9)

Mouse: pressed this frame, held this frame, hover, entered, left, released.
Keyboard: key down, key up, key pressed this frame (a toggle that lasts one
frame). The data comes from the `globals.h` variables the OS drivers fill;
the listener helpers arrive with the compositor in Part 9.

## Does it use SIMD? What is the FPS target?

No SIMD — plain scalar C++ with extreme per-layer optimization and dirty
rectangles. Target: 60 FPS, even on weak CPUs.

## How does layout work? (Part 10)

Like HTML/CSS: `display: flex` and `display: grid` subsets with CSS-like
property behavior.

## How does inherited positioning work?

Create a parent (a container, or any element), then attach children with
the `parent` property. Child `x`/`y` are relative to the parent by default,
recursively up the chain. A window is exactly this pattern: a rounded
parent rectangle with `overflow` hidden, a topbar child at `(0, 0)` made
draggable in Part 9 — the topbar is the handle that moves the whole window.

## How do gradients, box shadow and antialiasing work?

A `gradient` property fills shapes with a linear gradient between two RGBA
stops along an angle in degrees. `box-shadow` draws the element's rounded
rectangle behind it, shifted by the offset, expanded by the spread, with the
alpha falling off across the blur radius in layered steps — no per-pixel
Gaussian blur, which keeps it cheap enough for weak CPUs. Shape edges
(circles, rounded corners, triangles, hexagons, lines and outlines) are
antialiased analytically from signed-distance coverage, with no
supersampling and no SIMD.

## What is textshell? (Part 11)

A dedicated element for shells and terminals: a giant grid of character
cells that can be selected cell by cell — even empty cells, like the
Windows Terminal. It has a thick caret bar, Ctrl+C/Ctrl+V copy/paste, is
fully customizable, and can show a response prompt on demand through the
API (the prompt input is hidden unless the application asks for it).
