/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdarg.h>

#include "../../api/c/wx.h"
#include "../../core/wx_core.h"
#include "wx_image_decode.h"

void wx_new_image(const char *name, int x, int y, int width, int height, int depth, const char *path)
{
    if (path == 0) {
        return;
    }
    void *raw_data = 0;
    size_t raw_size = 0;
    if (wx_core_read_file(path, &raw_data, &raw_size) != WX_OK) {
        return;
    }
    wx_decoded_image decoded;
    decoded.pixels = 0;
    decoded.width = 0;
    decoded.height = 0;
    bool ok = wx_image_decode(raw_data, raw_size, path, &decoded);
    wx_core_free(raw_data);
    if (!ok || decoded.pixels == 0) {
        return;
    }
    if (wx_core_create(WX_ELEMENT_IMAGE, name, x, y, width, height, depth, 0U, 0) != WX_OK) {
        wx_image_decode_free_pixels(decoded.pixels);
        return;
    }
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        wx_image_decode_free_pixels(decoded.pixels);
        return;
    }
    element->image_pixels = decoded.pixels;
    element->image_width = decoded.width;
    element->image_height = decoded.height;
    wx_core_mark_element_dirty(element);
}

int wx_edit_image(const char *name, const char *property, ...)
{
    wx_element *element = wx_core_find(name);
    if (element == 0 || element->type != WX_ELEMENT_IMAGE) {
        return WX_ERR_NOT_FOUND;
    }
    va_list args;
    va_start(args, property);
    int status = wx_core_edit(name, property, args);
    va_end(args);
    return status;
}

int wx_remove_image(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0 || element->type != WX_ELEMENT_IMAGE) {
        return WX_ERR_NOT_FOUND;
    }
    wx_image_decode_free_pixels(element->image_pixels);
    element->image_pixels = 0;
    return wx_core_remove(name);
}
