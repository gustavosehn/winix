/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_H
#define WX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum wx_status {
    WX_OK = 0,
    WX_ERR_INVALID_ARGUMENT = 1,
    WX_ERR_NOT_FOUND = 2,
    WX_ERR_FULL = 3,
    WX_ERR_NOT_INITIALIZED = 4,
    WX_ERR_UNSUPPORTED = 5
};

enum wx_overflow {
    WX_OVERFLOW_HIDDEN = 0,
    WX_OVERFLOW_VISIBLE = 1
};

enum wx_origin {
    WX_ORIGIN_TOP_LEFT = 0,
    WX_ORIGIN_TOP_CENTER = 1,
    WX_ORIGIN_TOP_RIGHT = 2,
    WX_ORIGIN_CENTER_LEFT = 3,
    WX_ORIGIN_CENTER = 4,
    WX_ORIGIN_CENTER_RIGHT = 5,
    WX_ORIGIN_BOTTOM_LEFT = 6,
    WX_ORIGIN_BOTTOM_CENTER = 7,
    WX_ORIGIN_BOTTOM_RIGHT = 8
};

typedef void *(*wx_alloc_fn)(size_t size);
typedef void (*wx_free_fn)(void *ptr);
typedef void (*wx_read_file_fn)(const char *path, void **out_data, size_t *out_size);
typedef void (*wx_flush_fn)(const uint32_t *pixels, int width, int height, int stride, int x, int y, int dirty_width, int dirty_height);

typedef struct wx_init_config {
    int width;
    int height;
    wx_alloc_fn alloc;
    wx_free_fn free_fn;
    wx_read_file_fn read_file;
    wx_flush_fn flush;
} wx_init_config_t;

int wx_init(const wx_init_config_t *config);
int wx_tick(uint32_t now_ms);
void wx_shutdown(void);
enum wx_profile_stage {
    WX_PROFILE_CLEAR = 0,
    WX_PROFILE_DRAW = 1,
    WX_PROFILE_BLIT = 2,
    WX_PROFILE_FLUSH = 3
};

uint64_t wx_profile_cycles(int stage);
void wx_profile_reset(void);

int wx_get_screen_width(void);
int wx_get_screen_height(void);
int wx_get_property(const char *name, const char *property, void *out_value);

int wx_just_pressed(const char *name);
int wx_is_pressed(const char *name);
int wx_just_released(const char *name);
int wx_is_released(const char *name);
int wx_is_hovered(const char *name);
int wx_just_entered(const char *name);
int wx_just_left(const char *name);
int wx_get_mouse_x(const char *name);
int wx_get_mouse_y(const char *name);
enum wx_easing {
    WX_EASE_LINEAR = 0,
    WX_EASE_IN = 1,
    WX_EASE_OUT = 2,
    WX_EASE_IN_OUT = 3,
    WX_EASE = 4
};

enum wx_animation_action {
    WX_ANIMATION_NONE = 0,
    WX_ANIMATION_DESTROY = 1
};

void wx_new_keyframe(const char *target, const char *name, int inherit_children, int origin_center, const char *property, int use_current, double start_value, double end_value, int duration_ms, int easing);
void wx_keyframe_after(const char *target, const char *name, int action);
void wx_keyframe_cancel(const char *target, const char *name);

int wx_key_down(const char *key);
int wx_key_just_pressed(const char *key);
int wx_key_just_released(const char *key);

void wx_new_rectangle(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba);
int wx_edit_rectangle(const char *name, const char *property, ...);
int wx_remove_rectangle(const char *name);

void wx_new_circle(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba);
int wx_edit_circle(const char *name, const char *property, ...);
int wx_remove_circle(const char *name);

void wx_new_triangle(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba);
int wx_edit_triangle(const char *name, const char *property, ...);
int wx_remove_triangle(const char *name);

void wx_new_hexagon(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba);
int wx_edit_hexagon(const char *name, const char *property, ...);
int wx_remove_hexagon(const char *name);

void wx_new_line(const char *name, int x, int y, int width, int height, int depth, int thickness, uint32_t color_rgba);
int wx_edit_line(const char *name, const char *property, ...);
int wx_remove_line(const char *name);

void wx_new_image(const char *name, int x, int y, int width, int height, int depth, const char *path);
int wx_edit_image(const char *name, const char *property, ...);
int wx_remove_image(const char *name);

void wx_new_container(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba);
int wx_edit_container(const char *name, const char *property, ...);
int wx_remove_container(const char *name);

void wx_new_text(const char *name, int x, int y, int depth, const char *font_path, int font_size, uint32_t color_rgba, const char *text);
int wx_edit_text(const char *name, const char *property, ...);
int wx_remove_text(const char *name);

#ifdef __cplusplus
}
#endif

#endif
