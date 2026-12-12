/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_GRADIENT_H
#define WX_GRADIENT_H

#include <stdint.h>

struct wx_gradient {
    bool enabled;
    double angle;
    uint32_t start;
    uint32_t end;
};

struct wx_gradient_context {
    const wx_gradient *gradient;
    double dir_x;
    double dir_y;
    double center_x;
    double center_y;
    double min_projection;
    double max_projection;
    double inv_range;
    int64_t step_x_fixed;
    int64_t step_y_fixed;
    int64_t base_fixed;
    int origin_x;
    int origin_y;
};

void wx_gradient_init(wx_gradient_context *context, const wx_gradient *gradient, int x, int y, int width, int height);
uint32_t wx_gradient_color(const wx_gradient_context *context, uint32_t solid_color, int px, int py);
uint32_t wx_gradient_color_fixed(const wx_gradient_context *context, uint32_t solid_color, int64_t t_fixed);

#endif
