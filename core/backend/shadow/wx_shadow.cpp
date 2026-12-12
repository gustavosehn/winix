/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_shadow.h"

static int wx_shadow_clamp_radius(int radius, int width, int height)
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

static int wx_shadow_isqrt(int value)
{
    if (value <= 0) {
        return 0;
    }
    int guess = value / 2 + 1;
    for (int i = 0; i < 12; i++) {
        int next = (guess + value / guess) / 2;
        if (next >= guess) {
            break;
        }
        guess = next;
    }
    while ((guess + 1) * (guess + 1) <= value) {
        guess++;
    }
    while (guess * guess > value) {
        guess--;
    }
    return guess;
}

void wx_shadow_draw(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, int offset_x, int offset_y, int blur, int spread, uint32_t color_rgba)
{
    uint32_t alpha = color_rgba & 0xFFU;
    if (alpha == 0U || width <= 0 || height <= 0) {
        return;
    }
    if (blur < 0) {
        blur = 0;
    }
    int inner_x = x + offset_x - spread;
    int inner_y = y + offset_y - spread;
    int inner_width = width + 2 * spread;
    int inner_height = height + 2 * spread;
    if (inner_width <= 0 || inner_height <= 0) {
        return;
    }
    int radius_tl = wx_shadow_clamp_radius(border_radius[0] + spread, inner_width, inner_height);
    int radius_tr = wx_shadow_clamp_radius(border_radius[1] + spread, inner_width, inner_height);
    int radius_br = wx_shadow_clamp_radius(border_radius[2] + spread, inner_width, inner_height);
    int radius_bl = wx_shadow_clamp_radius(border_radius[3] + spread, inner_width, inner_height);
    int outer_x = inner_x - blur;
    int outer_y = inner_y - blur;
    int outer_width = inner_width + 2 * blur;
    int outer_height = inner_height + 2 * blur;
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, outer_x, outer_y, outer_width, outer_height, &x0, &y0, &x1, &y1)) {
        return;
    }
    uint32_t red = (color_rgba >> 24) & 0xFFU;
    uint32_t green = (color_rgba >> 16) & 0xFFU;
    uint32_t blue = (color_rgba >> 8) & 0xFFU;
    int center_x = inner_x + inner_width / 2;
    int center_y = inner_y + inner_height / 2;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_clip(clip, px, py)) {
                continue;
            }
            int dx = 0;
            if (px < inner_x) {
                dx = inner_x - px;
            } else if (px >= inner_x + inner_width) {
                dx = px - (inner_x + inner_width) + 1;
            }
            int dy = 0;
            if (py < inner_y) {
                dy = inner_y - py;
            } else if (py >= inner_y + inner_height) {
                dy = py - (inner_y + inner_height) + 1;
            }
            int distance = 0;
            if (dx > 0 && dy > 0) {
                distance = wx_shadow_isqrt(dx * dx + dy * dy);
            } else if (dx > 0 || dy > 0) {
                distance = dx > dy ? dx : dy;
            } else {
                int radius = radius_tl;
                int corner_x = inner_x + radius_tl;
                int corner_y = inner_y + radius_tl;
                if (px >= center_x && py < center_y) {
                    radius = radius_tr;
                    corner_x = inner_x + inner_width - 1 - radius_tr;
                    corner_y = inner_y + radius_tr;
                } else if (px >= center_x && py >= center_y) {
                    radius = radius_br;
                    corner_x = inner_x + inner_width - 1 - radius_br;
                    corner_y = inner_y + inner_height - 1 - radius_br;
                } else if (px < center_x && py >= center_y) {
                    radius = radius_bl;
                    corner_x = inner_x + radius_bl;
                    corner_y = inner_y + inner_height - 1 - radius_bl;
                }
                int corner_dx = px - corner_x;
                int corner_dy = py - corner_y;
                if (corner_dx < 0) {
                    corner_dx = -corner_dx;
                }
                if (corner_dy < 0) {
                    corner_dy = -corner_dy;
                }
                if (corner_dx < radius && corner_dy < radius) {
                    int arc_distance = wx_shadow_isqrt(corner_dx * corner_dx + corner_dy * corner_dy);
                    if (arc_distance > radius) {
                        distance = arc_distance - radius;
                    }
                }
            }
            uint32_t factor = 255U;
            if (distance > 0) {
                if (blur <= 0) {
                    continue;
                }
                int scaled = distance * 255 / (blur + 1);
                if (scaled >= 255) {
                    continue;
                }
                factor = (uint32_t)(255 - scaled);
            }
            uint32_t layer_alpha = alpha * factor / 255U;
            uint32_t layer_color = (red << 24) | (green << 16) | (blue << 8) | layer_alpha;
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, layer_color);
        }
    }
}
