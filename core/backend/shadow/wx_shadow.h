/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_SHADOW_H
#define WX_SHADOW_H

#include <stdint.h>

#include "../../../compositor/wx_compositor.h"
#include "../../wx_core.h"
#include "../wx_raster.h"

void wx_shadow_draw(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int abs_x, int abs_y);
void wx_shadow_dispose(wx_element *element);

#endif
