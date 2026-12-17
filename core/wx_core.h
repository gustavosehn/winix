/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_CORE_H
#define WX_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "../api/c/wx.h"

#define WX_MAX_ELEMENTS 480
#define WX_MAX_NAME_LENGTH 128

enum wx_element_type {
    WX_EL_RECTANGLE = 0,
    WX_EL_CIRCLE = 1,
    WX_EL_TRIANGLE = 2,
    WX_EL_HEXAGON = 3,
    WX_EL_LINE = 4,
    WX_EL_IMAGE = 5,
    WX_EL_CONTAINER = 6,
    WX_EL_TEXT = 7
};

struct wx_element {
    char name[WX_MAX_NAME_LENGTH];
    int used;
    int visible;
    wx_element_type type;
    int x;
    int y;
    int width;
    int height;
    int depth;
    uint32_t color_rgba;
    int thickness;
    uint32_t sequence;
    int border_radius[4];
    int opacity;
    int overflow;
    int origin;
    double scale;
    double rotation;
    int outline_thickness;
    int outline_offset;
    double outline_angle;
    uint32_t outline_start;
    uint32_t outline_end;
    int has_gradient;
    double gradient_angle;
    uint32_t gradient_start;
    uint32_t gradient_end;
    int has_shadow;
    int shadow_offset_x;
    int shadow_offset_y;
    int shadow_blur;
    int shadow_spread;
    uint32_t shadow_color;
    int blur_radius;
    int backdrop_blur;
    int parent_index;
    int first_child_index;
    int next_sibling_index;
    uint32_t *image_pixels;
    int image_width;
    int image_height;
    char *image_path;
    char *text;
    char *font_path;
    void *font;
    void *font_data;
    void *glyph_cache;
    int glyph_cache_count;
    int glyph_cache_capacity;
    int font_size;
    int draggable;
    int resizable;
    int drag_hitbox_offset_x;
    int drag_hitbox_offset_y;
    int drag_hitbox_width;
    int drag_hitbox_height;
    int drag_hitbox_custom;
    int resize_hitbox_edge;
    int resize_corner_hitbox;
    int min_width;
    int min_height;
    int max_width;
    int max_height;
    uint32_t *surface_cache;
    int surface_width;
    int surface_height;
    int surface_origin_x;
    int surface_origin_y;
    int surface_valid;
    int surface_needs_update;
    int cache_stamp;
    void *shadow_slice;
    int shadow_slice_width;
    int shadow_slice_height;
    int shadow_key_blur;
    uint32_t shadow_key_color;
    int shadow_key_radius[4];
    uint32_t shadow_last_gen_ms;
    int shadow_generated;
    int hovered_prev;
    int hovered_entered;
    int hovered_left;
};

void *wx_core_alloc(size_t size);
void *wx_core_realloc(void *ptr, size_t size);
void wx_core_free(void *ptr);
int wx_core_absolute_x(const wx_element *element);
int wx_core_absolute_y(const wx_element *element);
int wx_core_set_parent(wx_element *element, const char *parent_name);
void wx_text_dispose(wx_element *element);
int wx_core_init(const wx_init_config_t *config);
void wx_core_shutdown(void);
int wx_core_is_initialized(void);
int wx_core_screen_width(void);
int wx_core_screen_height(void);
wx_element *wx_core_find(const char *name);
int wx_core_create(wx_element_type type, const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba, int thickness);
int wx_core_remove(const char *name);
int wx_core_edit_property(wx_element *element, const char *property, va_list args);
int wx_core_get_property(const char *name, const char *property, void *out_value);
void wx_core_mark_element_dirty(const wx_element *element);
void wx_core_invalidate_cache_chain(wx_element *element);
void wx_core_mark_rect(int x, int y, int width, int height);
int wx_core_render(void);
const wx_init_config_t *wx_core_config(void);
char *wx_core_copy_string(const char *text);
int wx_core_element_count(void);
wx_element *wx_core_element_at(int index);
const wx_element *wx_core_parent(const wx_element *element);
int wx_core_index_of(const wx_element *element);

#endif
