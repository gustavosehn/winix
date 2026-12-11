/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_RASTER_H
#define WX_RASTER_H

#include <stdint.h>

struct wx_draw_clip {
    int x;
    int y;
    int width;
    int height;
};

void wx_raster_clear_rect(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height);
void wx_raster_fill_rectangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba);
void wx_raster_fill_circle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba);
void wx_raster_fill_triangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba);
void wx_raster_fill_hexagon(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba);
void wx_raster_draw_line(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba);

#endif
