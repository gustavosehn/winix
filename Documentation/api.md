# API

The complete public contract is [`api/c/wx.h`](../api/c/wx.h). Everything
below is declared there.

## Lifecycle

```c
int wx_init(const wx_init_config_t *config);
int wx_tick(uint32_t now_ms);
void wx_shutdown(void);
int wx_get_screen_width(void);
int wx_get_screen_height(void);
```

`wx_init_config_t` carries the screen size plus four host callbacks:
`alloc`, `free_fn`, `read_file` and `flush`. The `flush` callback receives
the internal framebuffer and the rectangle that changed.

`wx_tick` is called once per frame with the current time in milliseconds.
It renders if anything changed and flushes each changed rectangle.

## Status codes

```c
WX_OK = 0,
WX_ERR_INVALID_ARGUMENT = 1,
WX_ERR_NOT_FOUND = 2,
WX_ERR_FULL = 3,
WX_ERR_NOT_INITIALIZED = 4,
WX_ERR_UNSUPPORTED = 5
```

## Elements

Creation functions return `void`:

- `wx_new_rectangle`, `wx_new_circle`, `wx_new_triangle`, `wx_new_hexagon`
- `wx_new_line`
- `wx_new_container`
- `wx_new_image`
- `wx_new_text`

For each type there is a matching `wx_edit_<type>(name, property, ...)` and
`wx_remove_<type>(name)` returning a status code. See
[elements.md](elements.md) and [properties.md](properties.md).

## Query

```c
int wx_get_property(const char *name, const char *property, void *out_value);
```

## Input and animation declarations

The header also declares mouse/keyboard listener queries
(`wx_just_pressed`, `wx_is_pressed`, `wx_is_hovered`, `wx_key_down`, …)
and keyframe animation functions (`wx_new_keyframe`,
`wx_keyframe_after`, `wx_keyframe_cancel`). These are part of the public
contract; their behavior arrives with the input and animation work. Until
then the listener queries return `0` and the keyframe calls are no-ops.

## Profiling

With `WX_PROFILE` defined at build time, `wx_profile_cycles(stage)`
(`WX_PROFILE_CLEAR`, `WX_PROFILE_DRAW`, `WX_PROFILE_BLIT`,
`WX_PROFILE_FLUSH`) returns accumulated cycle counts and
`wx_profile_reset()` clears them.
