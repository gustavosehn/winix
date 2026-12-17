/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_raster.h"

static int64_t wx_raster_isqrt64(uint64_t value)
{
    uint64_t result = 0;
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
    return (int64_t)result;
}

static void wx_raster_sin_cos_degrees(double degrees, double *out_sine, double *out_cosine)
{
    double pi = 3.14159265358979323846;
    double angle = degrees * pi / 180.0;
    while (angle > pi) {
        angle -= 2.0 * pi;
    }
    while (angle < -pi) {
        angle += 2.0 * pi;
    }
    double term = angle;
    double sine = angle;
    double angle2 = angle * angle;
    for (int n = 1; n <= 8; n++) {
        term *= -angle2 / (double)((2 * n) * (2 * n + 1));
        sine += term;
    }
    term = 1.0;
    double cosine = 1.0;
    for (int n = 1; n <= 8; n++) {
        term *= -angle2 / (double)((2 * n - 1) * (2 * n));
        cosine += term;
    }
    *out_sine = sine;
    *out_cosine = cosine;
}

struct wx_grad_ctx {
    int enabled;
    double cosine;
    double sine;
    double center_x;
    double center_y;
    double min_projection;
    double inv_range;
    uint32_t start;
    uint32_t end;
};

static void wx_gradient_init(wx_grad_ctx *ctx, const wx_gradient *gradient, int x, int y, int width, int height)
{
    ctx->enabled = gradient != 0 && gradient->enabled;
    ctx->cosine = 1.0;
    ctx->sine = 0.0;
    ctx->center_x = x + width / 2.0;
    ctx->center_y = y + height / 2.0;
    ctx->min_projection = 0.0;
    ctx->inv_range = 0.0;
    ctx->start = 0U;
    ctx->end = 0U;
    if (!ctx->enabled) {
        return;
    }
    wx_raster_sin_cos_degrees(gradient->angle, &ctx->sine, &ctx->cosine);
    ctx->start = gradient->start;
    ctx->end = gradient->end;
    double corners_x[4];
    double corners_y[4];
    corners_x[0] = x;
    corners_y[0] = y;
    corners_x[1] = x + width;
    corners_y[1] = y;
    corners_x[2] = x;
    corners_y[2] = y + height;
    corners_x[3] = x + width;
    corners_y[3] = y + height;
    double min_projection = 0.0;
    double max_projection = 0.0;
    for (int i = 0; i < 4; i++) {
        double projection = (corners_x[i] - ctx->center_x) * ctx->cosine + (corners_y[i] - ctx->center_y) * ctx->sine;
        if (i == 0 || projection < min_projection) {
            min_projection = projection;
        }
        if (i == 0 || projection > max_projection) {
            max_projection = projection;
        }
    }
    ctx->min_projection = min_projection;
    double range = max_projection - min_projection;
    ctx->inv_range = range > 0.0 ? 1.0 / range : 0.0;
}

static uint32_t wx_gradient_color(const wx_grad_ctx *ctx, uint32_t solid, int px, int py)
{
    if (!ctx->enabled || ctx->inv_range <= 0.0) {
        return solid;
    }
    double projection = (px + 0.5 - ctx->center_x) * ctx->cosine + (py + 0.5 - ctx->center_y) * ctx->sine;
    int t256 = (int)((projection - ctx->min_projection) * ctx->inv_range * 255.0 + 0.5);
    if (t256 < 0) {
        t256 = 0;
    }
    if (t256 > 255) {
        t256 = 255;
    }
    int inverse = 255 - t256;
    uint32_t red = (((ctx->start >> 24) & 0xFFU) * (uint32_t)inverse + ((ctx->end >> 24) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t green = (((ctx->start >> 16) & 0xFFU) * (uint32_t)inverse + ((ctx->end >> 16) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t blue = (((ctx->start >> 8) & 0xFFU) * (uint32_t)inverse + ((ctx->end >> 8) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t alpha = ((ctx->start & 0xFFU) * (uint32_t)inverse + (ctx->end & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    return (red << 24) | (green << 16) | (blue << 8) | alpha;
}

static void wx_raster_blend_coverage_value(uint32_t *__restrict__ framebuffer, int framebuffer_width, int px, int py, uint32_t color_rgba, int coverage)
{
    if (coverage <= 0) {
        return;
    }
    if (coverage > 255) {
        coverage = 255;
    }
    uint32_t alpha = (color_rgba & 0xFFU) * (uint32_t)coverage / 255U;
    wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, (color_rgba & 0xFFFFFF00U) | alpha);
}

static int wx_raster_rounded_coverage(int px, int py, int x, int y, int width, int height, const int *border_radius)
{
    int64_t dx = 2LL * px + 1 - (2LL * x + width);
    int64_t dy = 2LL * py + 1 - (2LL * y + height);
    int corner = 0;
    if (dx >= 0 && dy < 0) {
        corner = 1;
    } else if (dx >= 0 && dy >= 0) {
        corner = 2;
    } else if (dx < 0 && dy >= 0) {
        corner = 3;
    }
    int radius = wx_raster_clamp_radius(border_radius[corner], width, height);
    int64_t radius2 = 2LL * radius;
    int64_t max_radius2 = width < height ? width : height;
    if (radius2 > max_radius2) {
        radius2 = max_radius2;
    }
    int64_t qx = (dx < 0 ? -dx : dx) - ((int64_t)width - radius2);
    int64_t qy = (dy < 0 ? -dy : dy) - ((int64_t)height - radius2);
    int64_t sdf2;
    int64_t outer_x = qx > 0 ? qx : 0;
    int64_t outer_y = qy > 0 ? qy : 0;
    if (outer_x != 0 || outer_y != 0) {
        sdf2 = wx_raster_isqrt64((uint64_t)(outer_x * outer_x + outer_y * outer_y)) - radius2;
    } else {
        int64_t inner = qx > qy ? qx : qy;
        sdf2 = inner - radius2;
    }
    int64_t coverage = (1 - sdf2) * 127;
    if (coverage < 0) {
        coverage = 0;
    }
    if (coverage > 255) {
        coverage = 255;
    }
    return (int)coverage;
}

static int wx_raster_clip_bounds(int framebuffer_width, int framebuffer_height, int clip_x, int clip_y, int clip_width, int clip_height, int x, int y, int width, int height, int *out_x0, int *out_y0, int *out_x1, int *out_y1)
{
    int x0 = x > clip_x ? x : clip_x;
    int y0 = y > clip_y ? y : clip_y;
    int x1 = x + width < clip_x + clip_width ? x + width : clip_x + clip_width;
    int y1 = y + height < clip_y + clip_height ? y + height : clip_y + clip_height;
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > framebuffer_width) {
        x1 = framebuffer_width;
    }
    if (y1 > framebuffer_height) {
        y1 = framebuffer_height;
    }
    if (x1 <= x0 || y1 <= y0) {
        return 0;
    }
    *out_x0 = x0;
    *out_y0 = y0;
    *out_x1 = x1;
    *out_y1 = y1;
    return 1;
}

static uint32_t wx_raster_lerp_color(uint32_t start_rgba, uint32_t end_rgba, int t256)
{
    if (t256 < 0) {
        t256 = 0;
    }
    if (t256 > 255) {
        t256 = 255;
    }
    int inverse = 255 - t256;
    uint32_t red = (((start_rgba >> 24) & 0xFFU) * (uint32_t)inverse + ((end_rgba >> 24) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t green = (((start_rgba >> 16) & 0xFFU) * (uint32_t)inverse + ((end_rgba >> 16) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t blue = (((start_rgba >> 8) & 0xFFU) * (uint32_t)inverse + ((end_rgba >> 8) & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    uint32_t alpha = ((start_rgba & 0xFFU) * (uint32_t)inverse + (end_rgba & 0xFFU) * (uint32_t)t256 + 127U) / 255U;
    return (red << 24) | (green << 16) | (blue << 8) | alpha;
}

void wx_raster_clear_rect(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, int x, int y, int width, int height)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + width > framebuffer_width ? framebuffer_width : x + width;
    int y1 = y + height > framebuffer_height ? framebuffer_height : y + height;
    for (int py = y0; py < y1; py++) {
        uint32_t *row = framebuffer + py * framebuffer_width;
        for (int px = x0; px < x1; px++) {
            row[px] = 0U;
        }
    }
}

void wx_raster_fill_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    if (!ctx.enabled && (color_rgba & 0xFFU) == 255U && !clip->rounded) {
        uint32_t pixel = 0xFF000000U | ((color_rgba & 0xFFFFFF00U) >> 8);
        for (int py = y0; py < y1; py++) {
            uint32_t *row = framebuffer + py * framebuffer_width;
            for (int px = x0; px < x1; px++) {
                row[px] = pixel;
            }
        }
        return;
    }
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            if (wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py));
            }
        }
    }
}

void wx_raster_fill_rounded_rectangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, const int *border_radius, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            int coverage = wx_raster_rounded_coverage(px, py, x, y, width, height, border_radius);
            if (coverage > 0 && wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_coverage_value(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_fill_circle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    int64_t center_x2 = 2LL * x + width;
    int64_t center_y2 = 2LL * y + height;
    int64_t limit = (int64_t)width * height;
    int64_t inner_limit = limit * 7 / 8;
    int64_t outer_limit = limit * 9 / 8;
    for (int py = y0; py < y1; py++) {
        int64_t dy = (2LL * py + 1 - center_y2) * width;
        int64_t dy2 = dy * dy;
        if (dy2 > outer_limit * outer_limit) {
            continue;
        }
        for (int px = x0; px < x1; px++) {
            int64_t dx = (2LL * px + 1 - center_x2) * height;
            int64_t dist2 = dx * dx + dy2;
            int coverage;
            if (dist2 < inner_limit * inner_limit) {
                coverage = 255;
            } else if (dist2 > outer_limit * outer_limit) {
                continue;
            } else {
                int64_t dist = wx_raster_isqrt64((uint64_t)dist2);
                int64_t sdf2 = dist - limit;
                coverage = (int)((1 - sdf2) * 127);
                if (coverage < 0) {
                    coverage = 0;
                }
                if (coverage > 255) {
                    coverage = 255;
                }
            }
            if (coverage > 0 && wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_coverage_value(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py), coverage);
            }
        }
    }
}

void wx_raster_fill_triangle(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    int64_t ax = 2LL * x;
    int64_t ay = 2LL * (y + height);
    int64_t bx = 2LL * (x + width);
    int64_t by = 2LL * (y + height);
    int64_t cx = 2LL * x + width;
    int64_t cy = 2LL * y;
    for (int py = y0; py < y1; py++) {
        int64_t sample_y = 2LL * py + 1;
        for (int px = x0; px < x1; px++) {
            int64_t sample_x = 2LL * px + 1;
            int64_t c1 = (bx - ax) * (sample_y - ay) - (by - ay) * (sample_x - ax);
            int64_t c2 = (cx - bx) * (sample_y - by) - (cy - by) * (sample_x - bx);
            int64_t c3 = (ax - cx) * (sample_y - cy) - (ay - cy) * (sample_x - cx);
            if (((c1 >= 0 && c2 >= 0 && c3 >= 0) || (c1 <= 0 && c2 <= 0 && c3 <= 0)) && wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py));
            }
        }
    }
}

void wx_raster_fill_hexagon(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    int64_t vx[6];
    int64_t vy[6];
    vx[0] = 4LL * x + 2LL * width;
    vy[0] = 4LL * y;
    vx[1] = 4LL * (x + width);
    vy[1] = 4LL * y + height;
    vx[2] = 4LL * (x + width);
    vy[2] = 4LL * y + 3LL * height;
    vx[3] = 4LL * x + 2LL * width;
    vy[3] = 4LL * (y + height);
    vx[4] = 4LL * x;
    vy[4] = 4LL * y + 3LL * height;
    vx[5] = 4LL * x;
    vy[5] = 4LL * y + height;
    for (int py = y0; py < y1; py++) {
        int64_t sample_y = 4LL * py + 2;
        for (int px = x0; px < x1; px++) {
            int64_t sample_x = 4LL * px + 2;
            int positive = 0;
            int negative = 0;
            for (int i = 0; i < 6; i++) {
                int j = (i + 1) % 6;
                int64_t cross = (vx[j] - vx[i]) * (sample_y - vy[i]) - (vy[j] - vy[i]) * (sample_x - vx[i]);
                if (cross > 0) {
                    positive = 1;
                } else if (cross < 0) {
                    negative = 1;
                }
            }
            if (!(positive && negative) && wx_raster_point_in_clip(clip, px, py)) {
                wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py));
            }
        }
    }
}

void wx_raster_draw_line(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, int thickness, uint32_t color_rgba, const wx_gradient *gradient)
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    int expand = thickness > 1 ? thickness : 1;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x - expand, y - expand, width + 2 * expand + 1, height + 2 * expand + 1, &x0, &y0, &x1, &y1)) {
        return;
    }
    wx_grad_ctx ctx;
    wx_gradient_init(&ctx, gradient, x, y, width, height);
    int dx = width;
    int dy = height;
    int steps = dx < 0 ? -dx : dx;
    int step_y = dy < 0 ? -dy : dy;
    if (step_y > steps) {
        steps = step_y;
    }
    if (steps == 0) {
        steps = 1;
    }
    int radius = thickness / 2;
    for (int i = 0; i <= steps; i++) {
        int point_x = x + dx * i / steps;
        int point_y = y + dy * i / steps;
        int stamp_x0 = point_x - radius;
        int stamp_y0 = point_y - radius;
        int stamp_x1 = point_x + radius + 1;
        int stamp_y1 = point_y + radius + 1;
        if (stamp_x0 < x0) {
            stamp_x0 = x0;
        }
        if (stamp_y0 < y0) {
            stamp_y0 = y0;
        }
        if (stamp_x1 > x1) {
            stamp_x1 = x1;
        }
        if (stamp_y1 > y1) {
            stamp_y1 = y1;
        }
        int64_t radius2 = (int64_t)radius * radius;
        for (int py = stamp_y0; py < stamp_y1; py++) {
            int64_t diff_y = (int64_t)py - point_y;
            for (int px = stamp_x0; px < stamp_x1; px++) {
                int64_t diff_x = (int64_t)px - point_x;
                if ((diff_x * diff_x + diff_y * diff_y <= radius2 || thickness <= 1) && wx_raster_point_in_clip(clip, px, py)) {
                    wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, wx_gradient_color(&ctx, color_rgba, px, py));
                }
            }
        }
    }
}

void wx_raster_draw_outline(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int x, int y, int width, int height, const int *border_radius, int offset, int thickness, double angle_degrees, uint32_t color_start, uint32_t color_end)
{
    if (thickness <= 0) {
        return;
    }
    int expand = offset + thickness;
    int outer_x = x - expand;
    int outer_y = y - expand;
    int outer_width = width + 2 * expand;
    int outer_height = height + 2 * expand;
    int inner_x = x - offset;
    int inner_y = y - offset;
    int inner_width = width + 2 * offset;
    int inner_height = height + 2 * offset;
    int outer_radius[4];
    int inner_radius[4];
    for (int i = 0; i < 4; i++) {
        outer_radius[i] = border_radius[i] + expand;
        inner_radius[i] = border_radius[i] + offset;
    }
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, outer_x, outer_y, outer_width, outer_height, &x0, &y0, &x1, &y1)) {
        return;
    }
    double sine = 0.0;
    double cosine = 1.0;
    wx_raster_sin_cos_degrees(angle_degrees, &sine, &cosine);
    double center_x = outer_x + outer_width / 2.0;
    double center_y = outer_y + outer_height / 2.0;
    double corners_x[4];
    double corners_y[4];
    corners_x[0] = outer_x;
    corners_y[0] = outer_y;
    corners_x[1] = outer_x + outer_width;
    corners_y[1] = outer_y;
    corners_x[2] = outer_x;
    corners_y[2] = outer_y + outer_height;
    corners_x[3] = outer_x + outer_width;
    corners_y[3] = outer_y + outer_height;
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
            int outer_coverage = wx_raster_rounded_coverage(px, py, outer_x, outer_y, outer_width, outer_height, outer_radius);
            if (outer_coverage <= 0) {
                continue;
            }
            int inner_coverage = 0;
            if (inner_width > 0 && inner_height > 0) {
                inner_coverage = wx_raster_rounded_coverage(px, py, inner_x, inner_y, inner_width, inner_height, inner_radius);
            }
            int coverage = outer_coverage - inner_coverage;
            if (coverage <= 0) {
                continue;
            }
            if (!wx_raster_point_in_clip(clip, px, py)) {
                continue;
            }
            int t256 = 0;
            if (range > 0.0) {
                double projection = (px + 0.5 - center_x) * cosine + (py + 0.5 - center_y) * sine;
                double t = (projection - min_projection) / range;
                if (t < 0.0) {
                    t = 0.0;
                }
                if (t > 1.0) {
                    t = 1.0;
                }
                t256 = (int)(t * 255.0 + 0.5);
            }
            wx_raster_blend_coverage_value(framebuffer, framebuffer_width, px, py, wx_raster_lerp_color(color_start, color_end, t256), coverage);
        }
    }
}

void wx_raster_draw_image(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, const uint32_t *pixels, int image_width, int image_height, int x, int y, int width, int height, const int *border_radius, int opacity)
{
    if (pixels == 0 || image_width <= 0 || image_height <= 0 || width <= 0 || height <= 0) {
        return;
    }
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
    if (!wx_raster_clip_bounds(framebuffer_width, framebuffer_height, clip->x, clip->y, clip->width, clip->height, x, y, width, height, &x0, &y0, &x1, &y1)) {
        return;
    }
    for (int py = y0; py < y1; py++) {
        int src_y = (py - y) * image_height / height;
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_rounded(px, py, x, y, width, height, border_radius)) {
                continue;
            }
            if (!wx_raster_point_in_clip(clip, px, py)) {
                continue;
            }
            int src_x = (px - x) * image_width / width;
            uint32_t pixel = pixels[src_y * image_width + src_x];
            uint32_t alpha = ((pixel >> 24) & 0xFFU) * (uint32_t)opacity / 255U;
            if (alpha == 0U) {
                continue;
            }
            uint32_t color = (((pixel >> 16) & 0xFFU) << 24) | (((pixel >> 8) & 0xFFU) << 16) | ((pixel & 0xFFU) << 8) | alpha;
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
        }
    }
}
