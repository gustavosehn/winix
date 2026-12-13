# FAQ

## How does the engine get the current time?

The host passes milliseconds to `wx_tick(now_ms)` once per frame. The
engine never reads a clock by itself.

## Why does the host write input globals directly?

`compositor/globals.h` is the contract between the host drivers and the
engine: the host updates `mouse_x`, `mouse_y`, the button state variables
and the 84 key variables every frame, and the engine only reads them.

## What color format does the API use?

`uint32_t` values in `0xRRGGBBAA` order. The internal framebuffer stores
`0xAARRGGBB`.

## How does opacity work?

The `opacity` property (0..255) multiplies the alpha already present in
the element color.

## Why are only freestanding C headers used?

The 32-bit toolchain is built without C++ standard library headers. Engine
code includes only `<stdint.h>`, `<stddef.h>` and `<stdarg.h>` plus its own
headers.

## What does the build produce?

One relocatable `wx.o` per architecture, created with `ld -r`. The host OS
links that single object into its final binary.

## Which features are not active yet?

Image and text decoding, hierarchy/clipping, gradients, shadows, blur,
backdrop blur, keyframe animations, input listeners and drag/resize
behaviour. Their API declarations and property names already exist in the
public header; see [Documentation/properties.md](Documentation/properties.md)
for what is stored versus drawn today.
