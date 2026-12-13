/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_IMAGE_DECODE_H
#define WX_IMAGE_DECODE_H

#include <stdint.h>

#include "../../api/c/wx.h"

int wx_image_decode(const char *path, uint32_t **out_pixels, int *out_width, int *out_height);

#endif
