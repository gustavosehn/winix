# Winix Documentation

Documentation for the Winix Engine, a bare-metal graphics and window
compositor written in C++ with a C-compatible API.

- [Getting Started](getting-started.md) — initialize the engine and draw your first element
- [API Reference](api.md) — all public functions and status codes
- [Elements](elements.md) — rectangles, circles, triangles, hexagons and lines
- [Properties](properties.md) — border radius, opacity, outline, origin and more
- [Input](input.md) — mouse and keyboard state through `globals.h`
- [Build](build.md) — Makefile, CMake, Kbuild and Kconfig
- [Architecture](architecture.md) — how the engine is layered internally

Project status: Parts 1–3 are implemented (structure, core rendering and
properties). Images, fonts, containers, gradients, shadows, blur, animations,
drag/resize and layout land in Parts 4–11 — see the FAQ for the roadmap.
