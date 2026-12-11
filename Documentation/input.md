# Input

Winix does not manage keyboard or mouse drivers. The OS reads its own
drivers and writes the values into the global variables declared in
`compositor/globals.h` every frame. `wx_tick` reads them internally.

## Mouse variables

```c
int mouse_x;
int mouse_y;
int mouse_left_pressed;    // 1 only on the frame it was pressed
int mouse_left_down;       // 1 while held
int mouse_left_released;   // 1 only on the frame it was released
int mouse_right_pressed;
int mouse_right_down;
int mouse_right_released;
int mouse_middle_pressed;
int mouse_middle_down;
int mouse_middle_released;
```

## Keyboard variables

The `_pressed` / `_down` / `_released` pattern repeats for every key:
`key_a_pressed`, `key_a_down`, `key_a_released`, and so on for

- letters `a`–`z`
- digits `0`–`9`
- `f1`–`f12`
- arrows: `up`, `down`, `left`, `right`
- `space`, `enter`, `escape`, `tab`, `backspace`, `delete`, `insert`
- `home`, `end`, `page_up`, `page_down`
- `caps_lock`, `num_lock`, `scroll_lock`, `print_screen`, `pause`, `menu`
- modifiers: `shift`, `ctrl`, `alt`, `meta`
- punctuation: `minus`, `equal`, `left_bracket`, `right_bracket`,
  `semicolon`, `apostrophe`, `comma`, `period`, `slash`, `backslash`, `grave`

Write all of them every frame; Winix treats a `1` in `_pressed` as a
toggle that only counts toward the frame it was set.

## Event listeners

Mouse/keyboard listener helpers (`wx_just_pressed`, `wx_is_hovered`,
`wx_key_down`, …) and draggable/resizable hitboxes are implemented in
Part 9 by the compositor, on top of these globals.
