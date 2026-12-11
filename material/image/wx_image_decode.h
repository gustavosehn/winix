/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_IMAGE_DECODE_H
#define WX_IMAGE_DECODE_H

#include <stddef.h>
#include <stdint.h>

struct wx_decoded_image {
    uint32_t *pixels;
    int width;
    int height;
};

bool wx_image_decode(const void *data, size_t size, const char *path, wx_decoded_image *out);
void wx_image_decode_free_pixels(uint32_t *pixels);

#endif
