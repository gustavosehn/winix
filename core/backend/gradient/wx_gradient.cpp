/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_gradient.h"

#include "../wx_raster.h"

static uint32_t wx_gradient_lerp(uint32_t start, uint32_t end, int t255)
{
    if (t255 < 0) {
        t255 = 0;
    }
    if (t255 > 255) {
        t255 = 255;
    }
    uint32_t result = 0U;
    for (int shift = 24; shift >= 0; shift -= 8) {
        int start_channel = (int)((start >> shift) & 0xFFU);
        int end_channel = (int)((end >> shift) & 0xFFU);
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

void wx_gradient_init(wx_gradient_context *context, const wx_gradient *gradient, int x, int y, int width, int height)
{
    context->gradient = gradient;
    context->dir_x = 1.0;
    context->dir_y = 0.0;
    context->center_x = x + width / 2.0;
    context->center_y = y + height / 2.0;
    context->min_projection = 0.0;
    context->max_projection = 0.0;
    context->inv_range = 0.0;
    context->step_x_fixed = 0;
    context->step_y_fixed = 0;
    context->base_fixed = 0;
    context->origin_x = x;
    context->origin_y = y;
    if (gradient == 0 || !gradient->enabled) {
        return;
    }
    double sine = 0.0;
    double cosine = 0.0;
    wx_raster_sin_cos_degrees(gradient->angle, &sine, &cosine);
    context->dir_x = cosine;
    context->dir_y = sine;
    double corners_x[4] = {(double)x, (double)(x + width), (double)x, (double)(x + width)};
    double corners_y[4] = {(double)y, (double)y, (double)(y + height), (double)(y + height)};
    for (int i = 0; i < 4; i++) {
        double projection = (corners_x[i] - context->center_x) * context->dir_x + (corners_y[i] - context->center_y) * context->dir_y;
        if (i == 0 || projection < context->min_projection) {
            context->min_projection = projection;
        }
        if (i == 0 || projection > context->max_projection) {
            context->max_projection = projection;
        }
    }
    double range = context->max_projection - context->min_projection;
    context->inv_range = range > 0.0 ? 1.0 / range : 0.0;
    context->step_x_fixed = (int64_t)(context->dir_x * context->inv_range * 255.0 * 65536.0);
    context->step_y_fixed = (int64_t)(context->dir_y * context->inv_range * 255.0 * 65536.0);
    context->base_fixed = (int64_t)(((x + 0.5 - context->center_x) * context->dir_x + (y + 0.5 - context->center_y) * context->dir_y - context->min_projection) * context->inv_range * 255.0 * 65536.0);
}

uint32_t wx_gradient_color_fixed(const wx_gradient_context *context, uint32_t solid_color, int64_t t_fixed)
{
    if (context == 0 || context->gradient == 0 || !context->gradient->enabled) {
        return solid_color;
    }
    int t255 = (int)(t_fixed >> 16);
    return wx_gradient_lerp(context->gradient->start, context->gradient->end, t255);
}

uint32_t wx_gradient_color(const wx_gradient_context *context, uint32_t solid_color, int px, int py)
{
    if (context == 0 || context->gradient == 0 || !context->gradient->enabled) {
        return solid_color;
    }
    int64_t t_fixed = context->base_fixed + (int64_t)(px - context->origin_x) * context->step_x_fixed + (int64_t)(py - context->origin_y) * context->step_y_fixed;
    return wx_gradient_color_fixed(context, solid_color, t_fixed);
}
