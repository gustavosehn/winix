# Build

Winix builds every source into a single relocatable object, `wx.o`, produced
with `ld -r`. Your OS build just links that object into the final binary
(`.iso`, `.img`, ELF, …) — there is no other build step.

## Makefile

```
make            # 32-bit: i686-elf-g++ + i686-elf-ld → build/32/wx.o
make ARCH=64    # 64-bit (experimental): g++ -m64 → build/64/wx.o
make clean
```

The Makefile is portable to Windows `cmd.exe` (its `make` from the
i686-elf toolchain) — it avoids `mkdir -p`/`rm -rf` and uses flat object
files under `build/<arch>/`.

## CMake

```
cmake -B build-cmake
cmake --build build-cmake   # produces wx.o (target wx_giant)
```

## Kbuild / Kconfig

`Kbuild` lists every object for kernel-style composite linking
(`wx-y := …`, `obj-y += wx.o`), and `Kconfig` exposes `WINIX_ENGINE` and the
experimental `WINIX_ENGINE_64BIT_EXPERIMENTAL` options. They are declarative:
they take effect when the tree is built inside a kernel build system.

## Compiler notes

- Core code is C++ (`-std=c++17`, `-fno-exceptions -fno-rtti
  -fno-threadsafe-statics -ffreestanding -nostdlib`) with an `extern "C"` API.
- Only freestanding C headers (`<stdint.h>`, `<stddef.h>`, `<stdarg.h>`) are
  used. The common `i686-elf` toolchains are configured `--without-headers`,
  so libstdc++ headers such as `<cstdint>` do not exist there.
- No SIMD anywhere: plain scalar integer code, optimized for weak CPUs.

## Example

```
cd examples/labels
make        # builds labels.elf (multiboot mini OS using wx.o)
make run    # boots it on QEMU
```
