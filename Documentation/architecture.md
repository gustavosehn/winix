# Architecture

## Frame flow

```
host writes globals + calls wx_tick(now_ms)
  -> input update (currently a placeholder)
  -> render if anything is dirty
  -> flush callback per changed rectangle
```

## Element storage

Elements live in a fixed pool of 480 slots. Names are copied into the
element (maximum 128 characters). Lookup is by name. Draw order is depth
first, then creation sequence.

## Rendering

The engine owns an ARGB8888 backbuffer allocated through the host `alloc`
callback. Each frame, changed rectangles are cleared, elements intersecting
them are drawn in depth order clipped to the rectangle, and the rectangle
is handed to the host `flush` callback. When nothing changed, a tick does
no rendering and no flushing.

Colors enter the API as `0xRRGGBBAA`; the backbuffer stores
`0xAARRGGBB`. Blending is straight-alpha "over" compositing.

## Hierarchy

Elements form trees through the `parent` property. A child's `x`/`y` are
relative to its parent; absolute positions are resolved by walking the
chain. Removing a parent removes its whole subtree. A container with
hidden overflow clips its descendants to its own rounded rectangle.

## Host contract

The host OS provides:

- framebuffer setup and presentation (`flush`);
- memory (`alloc` / `free_fn`);
- file bytes (`read_file`) used later by image/text decoding;
- time, passed to `wx_tick`;
- raw input state through the variables declared in
  `compositor/globals.h`.

The public headers a host application needs are `api/c/wx.h` and
`compositor/globals.h`.

## Freestanding build

The engine compiles with `-ffreestanding -nostdlib` for the 32-bit target:
no libc, no exceptions, no RTTI. Only freestanding C headers are used.
Weak string-function stubs for bare metal live in `lib/compat/`.
