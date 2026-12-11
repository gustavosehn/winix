/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_CORE_H
#define WX_CORE_H

#include <stdarg.h>
#include <stdint.h>

#include "../api/c/wx.h"

enum wx_element_type : uint8_t {
    WX_ELEMENT_RECTANGLE = 0,
    WX_ELEMENT_CIRCLE = 1,
    WX_ELEMENT_TRIANGLE = 2,
    WX_ELEMENT_HEXAGON = 3,
    WX_ELEMENT_LINE = 4,
    WX_ELEMENT_IMAGE = 5,
    WX_ELEMENT_TEXT = 6
};

struct wx_element {
    char name[128];
    wx_element_type type;
    bool used;
    bool visible;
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
    double outline_angle;
    uint32_t outline_color_start;
    uint32_t outline_color_end;
    int outline_offset;
    uint32_t *image_pixels;
    int image_width;
    int image_height;
    void *font_data;
    void *font;
    char *text;
    int font_size;
};

void *wx_core_alloc(size_t size);
void wx_core_free(void *ptr);
int wx_core_read_file(const char *path, void **out_data, size_t *out_size);
int wx_core_init(const wx_init_config_t *config);
void wx_core_shutdown(void);
bool wx_core_is_initialized(void);
int wx_core_screen_width(void);
int wx_core_screen_height(void);
wx_element *wx_core_find(const char *name);
int wx_core_create(wx_element_type type, const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba, int thickness);
int wx_core_remove(const char *name);
int wx_core_edit(const char *name, const char *property, va_list args);
int wx_core_get_property(const char *name, const char *property, void *out_value);
void wx_core_mark_element_dirty(const wx_element *element);
int wx_core_render(void);

#endif
