/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_TEXT_H
#define WX_TEXT_H

#include <stdint.h>

#include "../../core/wx_core.h"
#include "../../core/backend/wx_raster.h"

void wx_text_draw(wx_element *element, uint32_t *framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip);
void wx_text_refresh_metrics(wx_element *element);
void wx_text_dispose(wx_element *element);

#endif
