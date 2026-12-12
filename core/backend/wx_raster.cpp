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

bool wx_raster_clip_bounds(int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int *out_x0, int *out_y0, int *out_x1, int *out_y1)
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

static const int wx_sin_table_q15[91] = {
    0, 572, 1144, 1715, 2286, 2856, 3425, 3993,
    4560, 5126, 5690, 6252, 6813, 7371, 7927, 8481,
    9032, 9580, 10126, 10668, 11207, 11743, 12275, 12803,
    13328, 13848, 14364, 14876, 15383, 15886, 16383, 16876,
    17364, 17846, 18323, 18794, 19260, 19720, 20173, 20621,
    21062, 21497, 21925, 22347, 22762, 23170, 23571, 23964,
    24351, 24730, 25101, 25465, 25821, 26169, 26509, 26841,
    27165, 27481, 27788, 28087, 28377, 28659, 28932, 29196,
    29451, 29697, 29934, 30162, 30381, 30591, 30791, 30982,
    31163, 31335, 31498, 31650, 31794, 31927, 32051, 32165,
    32269, 32364, 32448, 32523, 32587, 32642, 32687, 32722,
    32747, 32762, 32767,
};

void wx_raster_sin_cos_degrees(double degrees, double *out_sin, double *out_cos)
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
    double remainder = angle - quadrant * 90.0;
    int index = (int)remainder;
    double frac = remainder - index;
    if (index > 90) {
        index = 90;
    }
    double sine_value = 0.0;
    double cosine_value = 0.0;
    if (index >= 90) {
        sine_value = wx_sin_table_q15[90] / 32767.0;
        cosine_value = 0.0;
    } else {
        sine_value = (wx_sin_table_q15[index] * (1.0 - frac) + wx_sin_table_q15[index + 1] * frac) / 32767.0;
        double complement = 90.0 - remainder;
        int comp_index = (int)complement;
        double comp_frac = complement - comp_index;
        if (comp_index >= 90) {
            cosine_value = wx_sin_table_q15[90] / 32767.0;
        } else {
            cosine_value = (wx_sin_table_q15[comp_index] * (1.0 - comp_frac) + wx_sin_table_q15[comp_index + 1] * comp_frac) / 32767.0;
        }
    }
    switch (quadrant) {
        case 0:
            *out_sin = sine_value;
            *out_cos = cosine_value;
            break;
        case 1:
            *out_sin = cosine_value;
            *out_cos = -sine_value;
            break;
        case 2:
            *out_sin = -sine_value;
            *out_cos = -cosine_value;
            break;
        default:
            *out_sin = -cosine_value;
            *out_cos = sine_value;
            break;
    }
}

static uint32_t wx_raster_lerp_color255(uint32_t start_rgba, uint32_t end_rgba, int t255)
{
    if (t255 < 0) {
        t255 = 0;
    }
    if (t255 > 255) {
        t255 = 255;
    }
    uint32_t result = 0U;
    for (int shift = 24; shift >= 0; shift -= 8) {
        int start_channel = (int)((start_rgba >> shift) & 0xFFU);
        int end_channel = (int)((end_rgba >> shift) & 0xFFU);
        int channel = start_channel + (end_channel - start_channel) * t255 / 255;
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

static uint64_t wx_raster_isqrt64(uint64_t value)
{
    uint64_t result = 0U;
    uint64_t bit = 1ULL << 62;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0U) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

static double wx_raster_sqrt_double(double value)
{
    if (!(value > 0.0)) {
        return 0.0;
    }
    if (value > 4000000000.0) {
        value = 4000000000.0;
    }
    uint64_t scaled = (uint64_t)(value * 4294967296.0);
    return (double)wx_raster_isqrt64(scaled) / 65536.0;
}

static uint32_t wx_raster_coverage_from_sdf(double sdf)
{
    double coverage = 0.5 - sdf;
    if (coverage <= 0.0) {
        return 0U;
    }
    if (coverage >= 1.0) {
        return 255U;
    }
    return (uint32_t)(coverage * 255.0 + 0.5);
}

static void wx_raster_blend_coverage(uint32_t *__restrict__ framebuffer, int framebuffer_width, int px, int py, uint32_t color_rgba, uint32_t coverage)
{
    if (coverage == 0U) {
        return;
    }
    uint32_t alpha = (color_rgba & 0xFFU) * coverage / 255U;
    uint32_t color = (color_rgba & 0xFFFFFF00U) | alpha;
    wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
}

int32_t wx_raster_rounded_sdf(int px, int py, int x, int y, int width, int height, const int *border_radius)
{
    int64_t pxd = ((int64_t)px << 16) + 32768;
    int64_t pyd = ((int64_t)py << 16) + 32768;
    int64_t center_x = ((int64_t)x << 16) + ((int64_t)width << 15);
    int64_t center_y = ((int64_t)y << 16) + ((int64_t)height << 15);
    int radius_tl = wx_raster_clamp_radius(border_radius[0], width, height);
    int radius_tr = wx_raster_clamp_radius(border_radius[1], width, height);
    int radius_br = wx_raster_clamp_radius(border_radius[2], width, height);
    int radius_bl = wx_raster_clamp_radius(border_radius[3], width, height);
    int radius = radius_tl;
    if (pxd >= center_x && pyd < center_y) {
        radius = radius_tr;
    } else if (pxd >= center_x && pyd >= center_y) {
        radius = radius_br;
    } else if (pxd < center_x && pyd >= center_y) {
        radius = radius_bl;
    }
    int64_t abs_dx = pxd - center_x;
    if (abs_dx < 0) {
        abs_dx = -abs_dx;
    }
    int64_t abs_dy = pyd - center_y;
    if (abs_dy < 0) {
        abs_dy = -abs_dy;
    }
    int64_t qx = abs_dx - (((int64_t)width << 15) - ((int64_t)radius << 16));
    int64_t qy = abs_dy - (((int64_t)height << 15) - ((int64_t)radius << 16));
    int64_t outside_x = qx > 0 ? qx : 0;
    int64_t outside_y = qy > 0 ? qy : 0;
    int64_t outside_length = 0;
    if (outside_x > 0 && outside_y > 0) {
        outside_length = (int64_t)wx_raster_isqrt64((uint64_t)(outside_x * outside_x + outside_y * outside_y));
    } else if (outside_x > outside_y) {
        outside_length = outside_x;
    } else {
        outside_length = outside_y;
    }
    int64_t inside = qx > qy ? qx : qy;
    if (inside > 0) {
        inside = 0;
    }
    int64_t sdf = outside_length + inside - ((int64_t)radius << 16);
    if (sdf > 1073741824) {
        return 1073741824;
    }
    if (sdf < -1073741824) {
        return -1073741824;
    }
    return (int32_t)sdf;
}

static uint32_t wx_raster_coverage_from_sdf_fixed(int32_t sdf)
{
    int64_t coverage = (int64_t)32768 - (int64_t)sdf;
    if (coverage <= 0) {
        return 0U;
    }
    if (coverage >= 65536) {
        return 255U;
    }
    return (uint32_t)(coverage * 255 >> 16);
}

static bool wx_raster_ellipse_test8(int64_t x8, int64_t y8, int64_t center_x8, int64_t center_y8, int64_t radius_x8, int64_t radius_y8, int64_t limit)
{
    int64_t dx = (x8 - center_x8) * radius_y8;
    int64_t dy = (y8 - center_y8) * radius_x8;
    return dx * dx + dy * dy <= limit;
}

static bool wx_raster_convex_inside2x(int px, int py, const int64_t *vertices_x, const int64_t *vertices_y, int count, int sign)
{
    int64_t px2 = 2LL * px + 1;
    int64_t py2 = 2LL * py + 1;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        int64_t cross = 2LL * (vertices_x[j] - vertices_x[i]) * (py2 - 2LL * vertices_y[i]) - 2LL * (vertices_y[j] - vertices_y[i]) * (px2 - 2LL * vertices_x[i]);
        if (sign >= 0 ? cross < 0 : cross > 0) {
            return false;
        }
    }
    return true;
}

static void wx_raster_edge_lengths(const int64_t *vertices_x, const int64_t *vertices_y, int count, double *out_lengths)
{
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        double ex = (double)(vertices_x[j] - vertices_x[i]);
        double ey = (double)(vertices_y[j] - vertices_y[i]);
        double length = wx_raster_sqrt_double(ex * ex + ey * ey);
        out_lengths[i] = length > 0.0 ? length : 1.0;
    }
}

static int wx_raster_convex_sign(const int64_t *vertices_x, const int64_t *vertices_y, int count)
{
    double area2 = 0.0;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        area2 += (double)vertices_x[i] * (double)vertices_y[j] - (double)vertices_x[j] * (double)vertices_y[i];
    }
    return area2 >= 0.0 ? 1 : -1;
}

static double wx_raster_convex_sdf(double pxd, double pyd, const int64_t *vertices_x, const int64_t *vertices_y, const double *lengths, int count, int sign)
{
    double min_inside = 1e30;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        double cross = (double)(vertices_x[j] - vertices_x[i]) * (pyd - (double)vertices_y[i]) - (double)(vertices_y[j] - vertices_y[i]) * (pxd - (double)vertices_x[i]);
        double distance = cross / lengths[i];
        double inside = sign >= 0 ? distance : -distance;
        if (inside < min_inside) {
            min_inside = inside;
        }
    }
    return -min_inside;
}

static int wx_raster_floor_int(double value)
{
    int64_t truncated = (int64_t)value;
    return value < (double)truncated ? (int)(truncated - 1) : (int)truncated;
}

void wx_raster_clear_rect(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, 0, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    for (int py = y0; py < y1; py++) {
        uint32_t *row_ptr = &framebuffer[py * framebuffer_width + x0];
        uint32_t *ptr = row_ptr;
        int count = x1 - x0;
        __asm__ volatile("cld; rep stosl" : "+D"(ptr), "+c"(count) : "a"(0U) : "memory");
    }
}

void wx_raster_fill_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    bool use_gradient = gradient != 0 && gradient->enabled;
    bool rounded_clip = clip != 0 && clip->rounded;
    int64_t t_step = (int64_t)(gradient_ctx.dir_x * gradient_ctx.inv_range * 255.0 * 65536.0);
    int64_t step_r = 0;
    int64_t step_g = 0;
    int64_t step_b = 0;
    int64_t step_a = 0;
    if (use_gradient) {
        int start_r = (int)((gradient->start >> 24) & 0xFFU);
        int start_g = (int)((gradient->start >> 16) & 0xFFU);
        int start_b = (int)((gradient->start >> 8) & 0xFFU);
        int start_a = (int)(gradient->start & 0xFFU);
        int end_r = (int)((gradient->end >> 24) & 0xFFU);
        int end_g = (int)((gradient->end >> 16) & 0xFFU);
        int end_b = (int)((gradient->end >> 8) & 0xFFU);
        int end_a = (int)(gradient->end & 0xFFU);
        step_r = (int64_t)(end_r - start_r) * t_step / 255;
        step_g = (int64_t)(end_g - start_g) * t_step / 255;
        step_b = (int64_t)(end_b - start_b) * t_step / 255;
        step_a = (int64_t)(end_a - start_a) * t_step / 255;
    }
    if (!use_gradient && (color_rgba & 0xFFU) == 255U && !rounded_clip) {
        uint32_t packed = 0xFF000000U | (((color_rgba >> 24) & 0xFFU) << 16) | (((color_rgba >> 16) & 0xFFU) << 8) | ((color_rgba >> 8) & 0xFFU);
        for (int py = y0; py < y1; py++) {
            uint32_t *row_ptr = &framebuffer[py * framebuffer_width + x0];
            uint32_t *ptr = row_ptr;
            int count = x1 - x0;
            __asm__ volatile("cld; rep stosl" : "+D"(ptr), "+c"(count) : "a"(packed) : "memory");
        }
        return;
    }
    for (int py = y0; py < y1; py++) {
        int64_t t_fixed = (int64_t)(((x0 + 0.5 - gradient_ctx.center_x) * gradient_ctx.dir_x + (py + 0.5 - gradient_ctx.center_y) * gradient_ctx.dir_y - gradient_ctx.min_projection) * gradient_ctx.inv_range * 255.0 * 65536.0);
        uint32_t row_color = wx_gradient_color_fixed(&gradient_ctx, color_rgba, t_fixed);
        int64_t acc_r = (int64_t)((row_color >> 24) & 0xFFU) << 16;
        int64_t acc_g = (int64_t)((row_color >> 16) & 0xFFU) << 16;
        int64_t acc_b = (int64_t)((row_color >> 8) & 0xFFU) << 16;
        int64_t acc_a = (int64_t)(row_color & 0xFFU) << 16;
        for (int px = x0; px < x1; px++) {
            if (!rounded_clip || wx_raster_point_in_clip(clip, px, py)) {
                if (use_gradient) {
                    int r = (int)(acc_r >> 16);
                    int g = (int)(acc_g >> 16);
                    int b = (int)(acc_b >> 16);
                    int a = (int)(acc_a >> 16);
                    if (r < 0) r = 0;
                    if (r > 255) r = 255;
                    if (g < 0) g = 0;
                    if (g > 255) g = 255;
                    if (b < 0) b = 0;
                    if (b > 255) b = 255;
                    if (a < 0) a = 0;
                    if (a > 255) a = 255;
                    uint32_t *pixel = &framebuffer[py * framebuffer_width + px];
                    if (a == 255) {
                        *pixel = 0xFF000000U | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
                    } else if (a > 0) {
                        uint32_t color = ((uint32_t)r << 24) | ((uint32_t)g << 16) | ((uint32_t)b << 8) | (uint32_t)a;
                        wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
                    }
                    acc_r += step_r;
                    acc_g += step_g;
                    acc_b += step_b;
                    acc_a += step_a;
                } else if (wx_raster_point_in_clip(clip, px, py)) {
                    wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, wx_gradient_color(&gradient_ctx, color_rgba, px, py));
                }
            }
        }
    }
}

void wx_raster_fill_circle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    bool clip_rounded = clip != 0 && clip->rounded;
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    int64_t center_x8 = 8LL * x + 4LL * width;
    int64_t center_y8 = 8LL * y + 4LL * height;
    int64_t radius_x8 = 4LL * width;
    int64_t radius_y8 = 4LL * height;
    int64_t limit = radius_x8 * radius_x8 * radius_y8 * radius_y8;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            bool center_in = wx_raster_ellipse_test8(8LL * px + 4, 8LL * py + 4, center_x8, center_y8, radius_x8, radius_y8, limit);
            uint32_t coverage = 0U;
            if (center_in) {
                if (wx_raster_ellipse_test8(8LL * (px + 1) + 4, 8LL * py + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && wx_raster_ellipse_test8(8LL * (px - 1) + 4, 8LL * py + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && wx_raster_ellipse_test8(8LL * px + 4, 8LL * (py + 1) + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && wx_raster_ellipse_test8(8LL * px + 4, 8LL * (py - 1) + 4, center_x8, center_y8, radius_x8, radius_y8, limit)) {
                    coverage = 255U;
                }
            }
            if (coverage == 0U) {
                if (!center_in && !wx_raster_ellipse_test8(8LL * (px + 1) + 4, 8LL * py + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && !wx_raster_ellipse_test8(8LL * (px - 1) + 4, 8LL * py + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && !wx_raster_ellipse_test8(8LL * px + 4, 8LL * (py + 1) + 4, center_x8, center_y8, radius_x8, radius_y8, limit) && !wx_raster_ellipse_test8(8LL * px + 4, 8LL * (py - 1) + 4, center_x8, center_y8, radius_x8, radius_y8, limit)) {
                    continue;
                }
                int inside_count = 0;
                for (int sy = 0; sy < 4; sy++) {
                    for (int sx = 0; sx < 4; sx++) {
                        if (wx_raster_ellipse_test8(8LL * px + 2 * sx + 1, 8LL * py + 2 * sy + 1, center_x8, center_y8, radius_x8, radius_y8, limit)) {
                            inside_count++;
                        }
                    }
                }
                coverage = (uint32_t)(inside_count * 255 / 16);
            }
            if (coverage != 0U && (!clip_rounded || wx_raster_point_in_clip(clip, px, py))) {
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, wx_gradient_color(&gradient_ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_fill_triangle(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    bool clip_rounded = clip != 0 && clip->rounded;
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    const int64_t vertices_x[3] = {x + width / 2, x, x + width - 1};
    const int64_t vertices_y[3] = {y, y + height - 1, y + height - 1};
    double lengths[3];
    wx_raster_edge_lengths(vertices_x, vertices_y, 3, lengths);
    int sign = wx_raster_convex_sign(vertices_x, vertices_y, 3);
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            bool center_in = wx_raster_convex_inside2x(px, py, vertices_x, vertices_y, 3, sign);
            uint32_t coverage = 255U;
            if (center_in) {
                if (!(wx_raster_convex_inside2x(px + 1, py, vertices_x, vertices_y, 3, sign) && wx_raster_convex_inside2x(px - 1, py, vertices_x, vertices_y, 3, sign) && wx_raster_convex_inside2x(px, py + 1, vertices_x, vertices_y, 3, sign) && wx_raster_convex_inside2x(px, py - 1, vertices_x, vertices_y, 3, sign))) {
                    coverage = wx_raster_coverage_from_sdf(wx_raster_convex_sdf(px + 0.5, py + 0.5, vertices_x, vertices_y, lengths, 3, sign));
                }
            } else {
                if (!wx_raster_convex_inside2x(px + 1, py, vertices_x, vertices_y, 3, sign) && !wx_raster_convex_inside2x(px - 1, py, vertices_x, vertices_y, 3, sign) && !wx_raster_convex_inside2x(px, py + 1, vertices_x, vertices_y, 3, sign) && !wx_raster_convex_inside2x(px, py - 1, vertices_x, vertices_y, 3, sign)) {
                    continue;
                }
                coverage = wx_raster_coverage_from_sdf(wx_raster_convex_sdf(px + 0.5, py + 0.5, vertices_x, vertices_y, lengths, 3, sign));
            }
            if (coverage != 0U && (!clip_rounded || wx_raster_point_in_clip(clip, px, py))) {
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, wx_gradient_color(&gradient_ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_fill_hexagon(uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    bool clip_rounded = clip != 0 && clip->rounded;
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    const int64_t vertices_x[6] = {x + width / 4, x + (3 * width) / 4, x + width - 1, x + (3 * width) / 4, x + width / 4, x};
    const int64_t vertices_y[6] = {y, y, y + height / 2, y + height - 1, y + height - 1, y + height / 2};
    double lengths[6];
    wx_raster_edge_lengths(vertices_x, vertices_y, 6, lengths);
    int sign = wx_raster_convex_sign(vertices_x, vertices_y, 6);
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            bool center_in = wx_raster_convex_inside2x(px, py, vertices_x, vertices_y, 6, sign);
            uint32_t coverage = 255U;
            if (center_in) {
                if (!(wx_raster_convex_inside2x(px + 1, py, vertices_x, vertices_y, 6, sign) && wx_raster_convex_inside2x(px - 1, py, vertices_x, vertices_y, 6, sign) && wx_raster_convex_inside2x(px, py + 1, vertices_x, vertices_y, 6, sign) && wx_raster_convex_inside2x(px, py - 1, vertices_x, vertices_y, 6, sign))) {
                    coverage = wx_raster_coverage_from_sdf(wx_raster_convex_sdf(px + 0.5, py + 0.5, vertices_x, vertices_y, lengths, 6, sign));
                }
            } else {
                if (!wx_raster_convex_inside2x(px + 1, py, vertices_x, vertices_y, 6, sign) && !wx_raster_convex_inside2x(px - 1, py, vertices_x, vertices_y, 6, sign) && !wx_raster_convex_inside2x(px, py + 1, vertices_x, vertices_y, 6, sign) && !wx_raster_convex_inside2x(px, py - 1, vertices_x, vertices_y, 6, sign)) {
                    continue;
                }
                coverage = wx_raster_coverage_from_sdf(wx_raster_convex_sdf(px + 0.5, py + 0.5, vertices_x, vertices_y, lengths, 6, sign));
            }
            if (coverage != 0U && (!clip_rounded || wx_raster_point_in_clip(clip, px, py))) {
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, wx_gradient_color(&gradient_ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_draw_line(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba, const wx_gradient *gradient)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    if (thickness <= 0) {
        thickness = 1;
    }
    double ax = x + 0.5;
    double ay = y + 0.5;
    double bx = x + width - 0.5;
    double by = y + height - 0.5;
    double half = thickness / 2.0;
    double min_x_d = ax < bx ? ax : bx;
    double min_y_d = ay < by ? ay : by;
    double max_x_d = ax > bx ? ax : bx;
    double max_y_d = ay > by ? ay : by;
    int bounds_x = wx_raster_floor_int(min_x_d - half - 1.0);
    int bounds_y = wx_raster_floor_int(min_y_d - half - 1.0);
    int bounds_w = wx_raster_floor_int(max_x_d + half + 1.0) - bounds_x + 1;
    int bounds_h = wx_raster_floor_int(max_y_d + half + 1.0) - bounds_y + 1;
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, bounds_x, bounds_y, bounds_w, bounds_h, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    double segment_x = bx - ax;
    double segment_y = by - ay;
    double length2 = segment_x * segment_x + segment_y * segment_y;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            double center_x = px + 0.5;
            double center_y = py + 0.5;
            double t = 0.0;
            if (length2 > 0.0) {
                t = ((center_x - ax) * segment_x + (center_y - ay) * segment_y) / length2;
                if (t < 0.0) {
                    t = 0.0;
                } else if (t > 1.0) {
                    t = 1.0;
                }
            }
            double closest_x = ax + segment_x * t;
            double closest_y = ay + segment_y * t;
            double dist_x = center_x - closest_x;
            double dist_y = center_y - closest_y;
            double distance = wx_raster_sqrt_double(dist_x * dist_x + dist_y * dist_y);
            uint32_t coverage = wx_raster_coverage_from_sdf(distance - half);
            if (coverage != 0U && wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, wx_gradient_color(&gradient_ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_fill_rounded_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_gradient_context gradient_ctx;
    wx_gradient_init(&gradient_ctx, gradient, x, y, width, height);
    bool clip_rounded = clip != 0 && clip->rounded;
    int max_radius = 0;
    for (int i = 0; i < 4; i++) {
        int clamped = wx_raster_clamp_radius(border_radius[i], width, height);
        if (clamped > max_radius) {
            max_radius = clamped;
        }
    }
    int64_t t_step = (int64_t)(gradient_ctx.dir_x * gradient_ctx.inv_range * 255.0 * 65536.0);
    for (int py = y0; py < y1; py++) {
        int64_t t_fixed = (int64_t)(((x0 + 0.5 - gradient_ctx.center_x) * gradient_ctx.dir_x + (py + 0.5 - gradient_ctx.center_y) * gradient_ctx.dir_y - gradient_ctx.min_projection) * gradient_ctx.inv_range * 255.0 * 65536.0);
        for (int px = x0; px < x1; px++) {
            uint32_t coverage = 255U;
            bool in_corner_zone = (px < x + max_radius || px >= x + width - max_radius) && (py < y + max_radius || py >= y + height - max_radius);
            if (in_corner_zone) {
                coverage = wx_raster_coverage_from_sdf_fixed(wx_raster_rounded_sdf(px, py, x, y, width, height, border_radius));
            }
            if (coverage != 0U && (!clip_rounded || wx_raster_point_in_clip(clip, px, py))) {
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, wx_gradient_color_fixed(&gradient_ctx, color_rgba, t_fixed), coverage);
            }
            t_fixed += t_step;
        }
    }
}

void wx_raster_draw_outline(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, int outline_offset, int outline_thickness, double outline_angle, uint32_t color_start_rgba, uint32_t color_end_rgba)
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
    double inv_range = range > 0.0 ? 1.0 / range : 0.0;
    int64_t t_step_fixed = (int64_t)(cosine * inv_range * 255.0 * 65536.0);
    for (int py = y0; py < y1; py++) {
        int spans[2][2];
        int span_count = 0;
        if (py < inner_y || py >= inner_y + inner_height) {
            spans[0][0] = outer_x;
            spans[0][1] = outer_x + outer_width;
            span_count = 1;
        } else {
            spans[0][0] = outer_x;
            spans[0][1] = inner_x;
            spans[1][0] = inner_x + inner_width;
            spans[1][1] = outer_x + outer_width;
            span_count = 2;
        }
        for (int span_index = 0; span_index < span_count; span_index++) {
            int span_x0 = spans[span_index][0] < x0 ? x0 : spans[span_index][0];
            int span_x1 = spans[span_index][1] > x1 ? x1 : spans[span_index][1];
            int64_t t_fixed = (int64_t)(((span_x0 + 0.5 - center_x) * cosine + (py + 0.5 - center_y) * sine - min_projection) * inv_range * 255.0 * 65536.0);
            for (int px = span_x0; px < span_x1; px++) {
                int t255 = (int)(t_fixed >> 16);
                t_fixed += t_step_fixed;
                uint32_t outer_coverage = wx_raster_coverage_from_sdf_fixed(wx_raster_rounded_sdf(px, py, outer_x, outer_y, outer_width, outer_height, outer_radius));
                if (outer_coverage == 0U) {
                    continue;
                }
                uint32_t inner_coverage = 0U;
                if (inner_width > 0 && inner_height > 0) {
                    inner_coverage = wx_raster_coverage_from_sdf_fixed(wx_raster_rounded_sdf(px, py, inner_x, inner_y, inner_width, inner_height, inner_radius));
                }
                int outline_coverage = (int)outer_coverage - (int)inner_coverage;
                if (outline_coverage <= 0) {
                    continue;
                }
                if (!wx_raster_point_in_clip(clip, px, py)) {
                    continue;
                }
                uint32_t color = wx_raster_lerp_color255(color_start_rgba, color_end_rgba, t255);
                wx_raster_blend_coverage(framebuffer, framebuffer_width, px, py, color, (uint32_t)outline_coverage);
            }
        }
    }
}

void wx_raster_draw_image(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, const uint32_t *image_pixels, int image_width, int image_height, int x, int y, int width, int height, const int *border_radius, int opacity)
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
    bool clip_rounded = clip != 0 && clip->rounded;
    for (int py = y0; py < y1; py++) {
        int src_y = (py - y) * image_height / height;
        int src_step = (image_width << 16) / width;
        int64_t src_fixed = (int64_t)(x0 - x) * src_step;
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_rounded(px, py, x, y, width, height, border_radius)) {
                src_fixed += src_step;
                continue;
            }
            int src_x = (int)(src_fixed >> 16);
            if (src_x >= image_width) {
                src_x = image_width - 1;
            }
            src_fixed += src_step;
            uint32_t pixel = image_pixels[src_y * image_width + src_x];
            uint32_t red = (pixel >> 16) & 0xFFU;
            uint32_t green = (pixel >> 8) & 0xFFU;
            uint32_t blue = pixel & 0xFFU;
            uint32_t alpha = ((pixel >> 24) & 0xFFU) * (uint32_t)opacity / 255U;
            if (!(!clip_rounded || wx_raster_point_in_clip(clip, px, py))) {
                continue;
            }
            uint32_t color = (red << 24) | (green << 16) | (blue << 8) | alpha;
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
        }
    }
}
