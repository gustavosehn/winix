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

static int wx_raster_clamp_radius(int radius, int width, int height)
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

static bool wx_raster_point_in_rounded(int px, int py, int x, int y, int width, int height, const int *border_radius)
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

static double wx_raster_sin_poly(double x)
{
    double term = x;
    double sum = x;
    double x2 = x * x;
    for (int n = 1; n <= 8; n++) {
        term *= -x2 / ((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

static double wx_raster_cos_poly(double x)
{
    double term = 1.0;
    double sum = 1.0;
    double x2 = x * x;
    for (int n = 1; n <= 8; n++) {
        term *= -x2 / ((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

static void wx_raster_sin_cos_degrees(double degrees, double *out_sin, double *out_cos)
{
    double angle = degrees;
    double turns = (double)(int)(angle / 360.0);
    angle -= 360.0 * turns;
    if (angle < 0.0) {
        angle += 360.0;
    }
    int quadrant = (int)(angle / 90.0);
    if (quadrant > 3) {
        quadrant = 3;
    }
    double radians = (angle - quadrant * 90.0) * 3.141592653589793 / 180.0;
    double sine = wx_raster_sin_poly(radians);
    double cosine = wx_raster_cos_poly(radians);
    switch (quadrant) {
        case 0:
            *out_sin = sine;
            *out_cos = cosine;
            break;
        case 1:
            *out_sin = cosine;
            *out_cos = -sine;
            break;
        case 2:
            *out_sin = -sine;
            *out_cos = -cosine;
            break;
        default:
            *out_sin = -cosine;
            *out_cos = sine;
            break;
    }
}

static uint32_t wx_raster_lerp_color(uint32_t start_rgba, uint32_t end_rgba, double t)
{
    if (t < 0.0) {
        t = 0.0;
    }
    if (t > 1.0) {
        t = 1.0;
    }
    uint32_t result = 0U;
    for (int shift = 24; shift >= 0; shift -= 8) {
        int start_channel = (int)((start_rgba >> shift) & 0xFFU);
        int end_channel = (int)((end_rgba >> shift) & 0xFFU);
        int channel = (int)(start_channel + (end_channel - start_channel) * t);
        if (channel < 0) {
            channel = 0;
        }
        if (channel > 255) {
            channel = 255;
        }
        result |= (uint32_t)channel << shift;
    }
    return result;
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

void wx_raster_fill_rounded_rectangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, uint32_t color_rgba)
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
            if (wx_raster_point_in_rounded(px, py, x, y, width, height, border_radius)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color_rgba);
            }
        }
    }
}

void wx_raster_draw_outline(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, int outline_offset, int outline_thickness, double outline_angle, uint32_t color_start_rgba, uint32_t color_end_rgba)
{
    int expand = outline_offset + outline_thickness;
    if (outline_thickness <= 0 || expand <= 0 || width <= 0 || height <= 0) {
        return;
    }
    int outer_x = x - expand;
    int outer_y = y - expand;
    int outer_width = width + 2 * expand;
    int outer_height = height + 2 * expand;
    int inner_x = x - outline_offset;
    int inner_y = y - outline_offset;
    int inner_width = width + 2 * outline_offset;
    int inner_height = height + 2 * outline_offset;
    int outer_radius[4];
    int inner_radius[4];
    for (int i = 0; i < 4; i++) {
        outer_radius[i] = border_radius[i] + expand;
        inner_radius[i] = border_radius[i] + outline_offset;
    }
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, outer_x, outer_y, outer_width, outer_height, &x0, &y0, &x1, &y1)) {
        return;
    }
    double sine = 0.0;
    double cosine = 0.0;
    wx_raster_sin_cos_degrees(outline_angle, &sine, &cosine);
    double center_x = outer_x + outer_width / 2.0;
    double center_y = outer_y + outer_height / 2.0;
    double corners_x[4] = {(double)outer_x, (double)(outer_x + outer_width), (double)outer_x, (double)(outer_x + outer_width)};
    double corners_y[4] = {(double)outer_y, (double)outer_y, (double)(outer_y + outer_height), (double)(outer_y + outer_height)};
    double min_projection = 0.0;
    double max_projection = 0.0;
    for (int i = 0; i < 4; i++) {
        double projection = (corners_x[i] - center_x) * cosine + (corners_y[i] - center_y) * sine;
        if (i == 0 || projection < min_projection) {
            min_projection = projection;
        }
        if (i == 0 || projection > max_projection) {
            max_projection = projection;
        }
    }
    double range = max_projection - min_projection;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_rounded(px, py, outer_x, outer_y, outer_width, outer_height, outer_radius)) {
                continue;
            }
            if (wx_raster_point_in_rounded(px, py, inner_x, inner_y, inner_width, inner_height, inner_radius)) {
                continue;
            }
            double projection = (px + 0.5 - center_x) * cosine + (py + 0.5 - center_y) * sine;
            double t = range > 0.0 ? (projection - min_projection) / range : 0.0;
            uint32_t color = wx_raster_lerp_color(color_start_rgba, color_end_rgba, t);
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
        }
    }
}

void wx_raster_draw_image(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, const uint32_t *image_pixels, int image_width, int image_height, int x, int y, int width, int height, const int *border_radius, int opacity)
{
    if (image_pixels == 0 || image_width <= 0 || image_height <= 0 || width <= 0 || height <= 0) {
        return;
    }
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    for (int py = y0; py < y1; py++) {
        int src_y = (py - y) * image_height / height;
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_rounded(px, py, x, y, width, height, border_radius)) {
                continue;
            }
            int src_x = (px - x) * image_width / width;
            uint32_t pixel = image_pixels[src_y * image_width + src_x];
            uint32_t red = (pixel >> 16) & 0xFFU;
            uint32_t green = (pixel >> 8) & 0xFFU;
            uint32_t blue = pixel & 0xFFU;
            uint32_t alpha = ((pixel >> 24) & 0xFFU) * (uint32_t)opacity / 255U;
            uint32_t color = (red << 24) | (green << 16) | (blue << 8) | alpha;
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
        }
    }
}
