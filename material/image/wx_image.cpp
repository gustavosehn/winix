/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../../api/c/wx.h"
#include "../../core/wx_core.h"
#include "wx_image_decode.h"

void wx_new_image(const char *name, int x, int y, int width, int height, int depth, const char *path)
{
    int status = wx_core_create(WX_EL_IMAGE, name, x, y, width, height, depth, 0xFFFFFFFFU, 0);
    if (status != WX_OK) {
        return;
    }
    wx_element *element = wx_core_find(name);
    if (element != 0) {
        element->image_path = wx_core_copy_string(path);
        uint32_t *pixels = 0;
        int decoded_width = 0;
        int decoded_height = 0;
        if (wx_image_decode(path, &pixels, &decoded_width, &decoded_height) == WX_OK) {
            element->image_pixels = pixels;
            element->image_width = decoded_width;
            element->image_height = decoded_height;
        }
    }
}

int wx_edit_image(const char *name, const char *property, ...)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_IMAGE) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    va_list args;
    va_start(args, property);
    int status = wx_core_edit_property(element, property, args);
    va_end(args);
    return status;
}

int wx_remove_image(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_IMAGE) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    return wx_core_remove(name);
}
