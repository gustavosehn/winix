# Build

## Makefile

```
make            # build/32/wx.o with i686-elf (default)
make ARCH=64    # build/64/wx.o with the host compiler
make clean
```

The build compiles every engine source and links them into one relocatable
object with `ld -r`. The Makefile does not track header dependencies:
run `make clean` after changing any header.

## CMake

```
cmake -S . -B build-cmake
cmake --build build-cmake
```

This produces `wx.o` in the build directory by linking the engine objects
with `ld -r`.

## Kbuild / Kconfig

`Kbuild` lists the engine objects for in-tree kernel-style builds.
`Kconfig` provides the `WINIX` option that selects the engine.

## 32-bit target

The 32-bit build targets `i686-elf` bare metal:

- `-ffreestanding -nostdlib`
- no exceptions, no RTTI, no thread-safe statics
- only freestanding C headers (`<stdint.h>`, `<stddef.h>`, `<stdarg.h>`)

The maintainer toolchain may be built `--without-headers`, so engine code
must not include libstdc++ headers such as `<cstdint>`.

## 64-bit target

The 64-bit build uses the host compiler and is experimental. It exists to
test the engine on a development machine.
