/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_raster.h"

static int wx_raster_max_int(int a, int b)
{
    return a > b ? a : b;
}

static int wx_raster_min_int(int a, int b)
{
    return a < b ? a : b;
}

static bool wx_raster_clip_bounds(int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int *out_x0, int *out_y0, int *out_x1, int *out_y1)
{
    int x0 = wx_raster_max_int(x, 0);
    int y0 = wx_raster_max_int(y, 0);
    int x1 = wx_raster_min_int(x + width, framebuffer_width);
    int y1 = wx_raster_min_int(y + height, framebuffer_height);
    if (clip != 0) {
        x0 = wx_raster_max_int(x0, clip->x);
        y0 = wx_raster_max_int(y0, clip->y);
        x1 = wx_raster_min_int(x1, clip->x + clip->width);
        y1 = wx_raster_min_int(y1, clip->y + clip->height);
    }
    if (x1 <= x0 || y1 <= y0) {
        return false;
    }
    *out_x0 = x0;
    *out_y0 = y0;
    *out_x1 = x1;
    *out_y1 = y1;
    return true;
}

static void wx_raster_blend_pixel(uint32_t *framebuffer, int framebuffer_width, int x, int y, uint32_t color_rgba)
{
    uint32_t alpha = color_rgba & 0xFFU;
    if (alpha == 0U) {
        return;
    }
    uint32_t red = (color_rgba >> 24) & 0xFFU;
    uint32_t green = (color_rgba >> 16) & 0xFFU;
    uint32_t blue = (color_rgba >> 8) & 0xFFU;
    uint32_t *pixel = &framebuffer[y * framebuffer_width + x];
    if (alpha == 255U) {
        *pixel = 0xFF000000U | (red << 16) | (green << 8) | blue;
        return;
    }
    uint32_t dst = *pixel;
    uint32_t dst_alpha = (dst >> 24) & 0xFFU;
    uint32_t dst_red = (dst >> 16) & 0xFFU;
    uint32_t dst_green = (dst >> 8) & 0xFFU;
    uint32_t dst_blue = dst & 0xFFU;
    uint32_t inverse = 255U - alpha;
    uint32_t out_red = (red * alpha + dst_red * inverse) / 255U;
    uint32_t out_green = (green * alpha + dst_green * inverse) / 255U;
    uint32_t out_blue = (blue * alpha + dst_blue * inverse) / 255U;
    uint32_t out_alpha = alpha + (dst_alpha * inverse) / 255U;
    *pixel = (out_alpha << 24) | (out_red << 16) | (out_green << 8) | out_blue;
}

static void wx_raster_plot_pixel(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, uint32_t color_rgba)
{
    if (x < 0 || y < 0 || x >= framebuffer_width || y >= framebuffer_height) {
        return;
    }
    if (clip != 0 && (x < clip->x || y < clip->y || x >= clip->x + clip->width || y >= clip->y + clip->height)) {
        return;
    }
    wx_raster_blend_pixel(framebuffer, framebuffer_width, x, y, color_rgba);
}

static int64_t wx_raster_cross(int64_t ax, int64_t ay, int64_t bx, int64_t by, int64_t px, int64_t py)
{
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

static bool wx_raster_inside_convex(int64_t px, int64_t py, const int64_t *vertices_x, const int64_t *vertices_y, int count)
{
    int64_t sign = 0;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        int64_t cross = wx_raster_cross(vertices_x[i], vertices_y[i], vertices_x[j], vertices_y[j], px, py);
        if (cross == 0) {
            continue;
        }
        if (sign == 0) {
            sign = cross > 0 ? 1 : -1;
        } else if ((cross > 0 ? 1 : -1) != sign) {
            return false;
        }
    }
    return true;
}

void wx_raster_clear_rect(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, 0, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            framebuffer[py * framebuffer_width + px] = 0U;
        }
    }
}

void wx_raster_fill_rectangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color_rgba);
        }
    }
}

void wx_raster_fill_circle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    int64_t w = width;
    int64_t h = height;
    int64_t limit = w * w * h * h;
    for (int py = y0; py < y1; py++) {
        int64_t dy = 2LL * (py - y) - h + 1;
        for (int px = x0; px < x1; px++) {
            int64_t dx = 2LL * (px - x) - w + 1;
            if (dx * dx * h * h + dy * dy * w * w <= limit) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color_rgba);
            }
        }
    }
}

void wx_raster_fill_triangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    const int64_t vertices_x[3] = {x + width / 2, x, x + width - 1};
    const int64_t vertices_y[3] = {y, y + height - 1, y + height - 1};
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if (wx_raster_inside_convex(px, py, vertices_x, vertices_y, 3)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color_rgba);
            }
        }
    }
}

void wx_raster_fill_hexagon(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    const int64_t vertices_x[6] = {x + width / 4, x + (3 * width) / 4, x + width - 1, x + (3 * width) / 4, x + width / 4, x};
    const int64_t vertices_y[6] = {y, y, y + height / 2, y + height - 1, y + height - 1, y + height / 2};
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if (wx_raster_inside_convex(px, py, vertices_x, vertices_y, 6)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color_rgba);
            }
        }
    }
}

void wx_raster_draw_line(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    if (thickness <= 0) {
        thickness = 1;
    }
    int x0 = x;
    int y0 = y;
    int x1 = x + width - 1;
    int y1 = y + height - 1;
    int dx = x1 >= x0 ? x1 - x0 : x0 - x1;
    int dy = y1 >= y0 ? y0 - y1 : y1 - y0;
    int step_x = x0 < x1 ? 1 : -1;
    int step_y = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    int half = thickness / 2;
    for (;;) {
        for (int by = y0 - half; by < y0 - half + thickness; by++) {
            for (int bx = x0 - half; bx < x0 - half + thickness; bx++) {
                wx_raster_plot_pixel(framebuffer, framebuffer_width, framebuffer_height, clip, bx, by, color_rgba);
            }
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int doubled = 2 * error;
        if (doubled >= dy) {
            error += dy;
            x0 += step_x;
        }
        if (doubled <= dx) {
            error += dx;
            y0 += step_y;
        }
    }
}
