/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_RASTER_H
#define WX_RASTER_H

#include <stdint.h>

#include "gradient/wx_gradient.h"

struct wx_draw_clip {
    int x;
    int y;
    int width;
    int height;
    bool rounded;
    int rounded_x;
    int rounded_y;
    int rounded_width;
    int rounded_height;
    int rounded_radii[4];
};

static inline int wx_raster_clamp_radius(int radius, int width, int height)
{
    int limit = width / 2;
    if (height / 2 < limit) {
        limit = height / 2;
    }
    if (radius < 0) {
        return 0;
    }
    return radius > limit ? limit : radius;
}


static inline bool wx_raster_point_in_rounded(int px, int py, int x, int y, int width, int height, const int *border_radius)
{
    if (px < x || py < y || px >= x + width || py >= y + height) {
        return false;
    }
    const int radius_tl = wx_raster_clamp_radius(border_radius[0], width, height);
    const int radius_tr = wx_raster_clamp_radius(border_radius[1], width, height);
    const int radius_br = wx_raster_clamp_radius(border_radius[2], width, height);
    const int radius_bl = wx_raster_clamp_radius(border_radius[3], width, height);
    int64_t dx = 0;
    int64_t dy = 0;
    int64_t radius = 0;
    if (radius_tl > 0 && px < x + radius_tl && py < y + radius_tl) {
        dx = 2LL * (px - (x + radius_tl)) + 1;
        dy = 2LL * (py - (y + radius_tl)) + 1;
        radius = radius_tl;
    } else if (radius_tr > 0 && px >= x + width - radius_tr && py < y + radius_tr) {
        dx = 2LL * (px - (x + width - radius_tr)) + 1;
        dy = 2LL * (py - (y + radius_tr)) + 1;
        radius = radius_tr;
    } else if (radius_br > 0 && px >= x + width - radius_br && py >= y + height - radius_br) {
        dx = 2LL * (px - (x + width - radius_br)) + 1;
        dy = 2LL * (py - (y + height - radius_br)) + 1;
        radius = radius_br;
    } else if (radius_bl > 0 && px < x + radius_bl && py >= y + height - radius_bl) {
        dx = 2LL * (px - (x + radius_bl)) + 1;
        dy = 2LL * (py - (y + height - radius_bl)) + 1;
        radius = radius_bl;
    } else {
        return true;
    }
    int64_t limit = 2LL * radius;
    return dx * dx + dy * dy <= limit * limit;
}


static inline void wx_raster_blend_pixel(uint32_t *__restrict__ framebuffer, int framebuffer_width, int x, int y, uint32_t color_rgba)
{
    uint32_t alpha = color_rgba & 0xFFU;
    if (alpha == 0U) {
        return;
    }
    uint32_t *pixel = &framebuffer[y * framebuffer_width + x];
    if (alpha == 255U) {
        uint32_t red = (color_rgba >> 24) & 0xFFU;
        uint32_t green = (color_rgba >> 16) & 0xFFU;
        uint32_t blue = (color_rgba >> 8) & 0xFFU;
        *pixel = 0xFF000000U | (red << 16) | (green << 8) | blue;
        return;
    }
    uint32_t dst = *pixel;
    uint32_t inverse = 255U - alpha;
    uint32_t src_rb = (((color_rgba >> 24) & 0xFFU) << 16) | ((color_rgba >> 8) & 0xFFU);
    uint32_t rb = src_rb * alpha + (dst & 0x00FF00FFU) * inverse;
    rb = ((rb + ((rb >> 8) & 0x00FF00FFU) + 0x00800080U) >> 8) & 0x00FF00FFU;
    uint32_t green = (((color_rgba >> 16) & 0xFFU) * alpha + ((dst >> 8) & 0xFFU) * inverse);
    green = (green + (green >> 8) + 128U) >> 8;
    uint32_t dst_alpha = (dst >> 24) & 0xFFU;
    uint32_t alpha_product = dst_alpha * inverse;
    uint32_t out_alpha = alpha + ((alpha_product + (alpha_product >> 8) + 128U) >> 8);
    *pixel = (out_alpha << 24) | rb | (green << 8);
}

static inline bool wx_raster_point_in_clip(const wx_draw_clip *clip, int px, int py)
{
    if (clip == 0 || !clip->rounded) {
        return true;
    }
    return wx_raster_point_in_rounded(px, py, clip->rounded_x, clip->rounded_y, clip->rounded_width, clip->rounded_height, clip->rounded_radii);
}


bool wx_raster_clip_bounds(int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int *out_x0, int *out_y0, int *out_x1, int *out_y1);
int32_t wx_raster_rounded_sdf(int px, int py, int x, int y, int width, int height, const int *border_radius);
void wx_raster_sin_cos_degrees(double degrees, double *out_sin, double *out_cos);

void wx_raster_clear_rect(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height);
void wx_raster_fill_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_circle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_triangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_hexagon(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_draw_line(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_rounded_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_draw_image(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, const uint32_t *image_pixels, int image_width, int image_height, int x, int y, int width, int height, const int *border_radius, int opacity);
void wx_raster_draw_outline(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, int outline_offset, int outline_thickness, double outline_angle, uint32_t color_start_rgba, uint32_t color_end_rgba);

#endif
