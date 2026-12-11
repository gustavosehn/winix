# Winix Engine

Bare-metal graphics and window engine in C++ with a C-compatible API,
written to run smoothly on very weak computers.

![Winix Engine running bare-metal on QEMU](examples/labels.png)

## Build

```
make            # build/32/wx.o via ld -r (i686-elf)
make ARCH=64    # build/64/wx.o (experimental)
```

CMake, Kbuild and Kconfig are supported too. The OS links the resulting
`wx.o` into its final binary; there is no other build step.

## Example

`examples/labels` is a bootable bare-metal mini OS that uses the engine:

```
cd examples/labels
make run
```

## Documentation

Start at [Documentation/README.md](Documentation/README.md). Quick answers
are in the [FAQ](FAQ.md).

## License

GNU GPL v3 or later. Copyright (C) 2026 Gustavo Sehn. See [LICENSE](LICENSE).
