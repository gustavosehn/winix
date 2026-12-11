# Winix Engine Examples

## labels

Bare-metal mini OS (multiboot) that uses the Winix Engine. It draws two
windows with topbars, a circle, a triangle, a hexagon, a moving slider and a
diagonal line, all through the `wx_new_*` / `wx_edit_*` API.

![Winix Engine labels example running bare-metal on QEMU](labels.png)

Run it:

```
cd examples/labels
make run
```

This builds the engine (`build/32/wx.o` via `ld -r`), links the mini OS and
boots it on QEMU (`qemu-system-i386 -vga std`).
