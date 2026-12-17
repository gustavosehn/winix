/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_RASTER_H
#define WX_RASTER_H

#include <stdint.h>

struct wx_gradient {
    int enabled;
    double angle;
    uint32_t start;
    uint32_t end;
};

static inline int wx_raster_clamp_radius(int radius, int width, int height)
{
    if (radius < 0) {
        return 0;
    }
    if (radius > width) {
        radius = width;
    }
    if (radius > height) {
        radius = height;
    }
    return radius;
}

static inline int wx_raster_point_in_rounded(int px, int py, int x, int y, int width, int height, const int *border_radius)
{
    if (px < x || py < y || px >= x + width || py >= y + height) {
        return 0;
    }
    int radius_tl = wx_raster_clamp_radius(border_radius[0], width, height);
    int radius_tr = wx_raster_clamp_radius(border_radius[1], width, height);
    int radius_br = wx_raster_clamp_radius(border_radius[2], width, height);
    int radius_bl = wx_raster_clamp_radius(border_radius[3], width, height);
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
        return 1;
    }
    int64_t limit = 2LL * radius;
    return dx * dx + dy * dy <= limit * limit;
}

struct wx_clip {
    int x;
    int y;
    int width;
    int height;
    int rounded;
    int rx;
    int ry;
    int rw;
    int rh;
    int radii[4];
};

static inline int wx_raster_point_in_clip(const wx_clip *clip, int px, int py)
{
    if (clip == 0 || !clip->rounded) {
        return 1;
    }
    return wx_raster_point_in_rounded(px, py, clip->rx, clip->ry, clip->rw, clip->rh, clip->radii);
}

static inline void wx_raster_blend_pixel(uint32_t *__restrict__ framebuffer, int framebuffer_width, int x, int y, uint32_t color_rgba)
{
    uint32_t alpha = color_rgba & 0xFFU;
    if (alpha == 0U) {
        return;
    }
    uint32_t source_red = (color_rgba >> 24) & 0xFFU;
    uint32_t source_green = (color_rgba >> 16) & 0xFFU;
    uint32_t source_blue = (color_rgba >> 8) & 0xFFU;
    uint32_t *pixel = &framebuffer[y * framebuffer_width + x];
    if (alpha == 255U) {
        *pixel = 0xFF000000U | (source_red << 16) | (source_green << 8) | source_blue;
        return;
    }
    uint32_t dst = *pixel;
    uint32_t dst_alpha = (dst >> 24) & 0xFFU;
    uint32_t inverse = 255U - alpha;
    uint32_t out_alpha = alpha + (dst_alpha * inverse + 127U) / 255U;
    uint32_t red;
    uint32_t green;
    uint32_t blue;
    if (dst_alpha == 255U) {
        red = (source_red * alpha + ((dst >> 16) & 0xFFU) * inverse + 127U) / 255U;
        green = (source_green * alpha + ((dst >> 8) & 0xFFU) * inverse + 127U) / 255U;
        blue = (source_blue * alpha + (dst & 0xFFU) * inverse + 127U) / 255U;
        *pixel = 0xFF000000U | (red << 16) | (green << 8) | blue;
        return;
    }
    uint32_t dst_red = (dst >> 16) & 0xFFU;
    uint32_t dst_green = (dst >> 8) & 0xFFU;
    uint32_t dst_blue = dst & 0xFFU;
    red = (source_red * alpha + (dst_red * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
    green = (source_green * alpha + (dst_green * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
    blue = (source_blue * alpha + (dst_blue * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
    if (red > 255U) {
        red = 255U;
    }
    if (green > 255U) {
        green = 255U;
    }
    if (blue > 255U) {
        blue = 255U;
    }
    *pixel = (out_alpha << 24) | (red << 16) | (green << 8) | blue;
}

void wx_raster_clear_rect(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height);
void wx_raster_fill_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_rounded_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, const int *border_radius, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_circle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_triangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_fill_hexagon(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_draw_line(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba, const wx_gradient *gradient);
void wx_raster_draw_outline(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, const int *border_radius, int offset, int thickness, double angle_degrees, uint32_t color_start, uint32_t color_end);
void wx_raster_draw_image(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, const uint32_t *pixels, int image_width, int image_height, int x, int y, int width, int height, const int *border_radius, int opacity);

#endif
