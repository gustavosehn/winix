/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_TEXT_H
#define WX_TEXT_H

#include <stdint.h>

#include "../../core/backend/wx_raster.h"
#include "../../core/wx_core.h"

void wx_text_draw(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int origin_x, int origin_y);

#endif
