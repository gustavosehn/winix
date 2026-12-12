/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_SHADOW_H
#define WX_SHADOW_H

#include <stdint.h>

#include "../wx_raster.h"

void wx_shadow_draw(uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int x, int y, int width, int height, const int *border_radius, int offset_x, int offset_y, int blur, int spread, uint32_t color_rgba);

#endif
