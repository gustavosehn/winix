/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../../api/c/wx.h"
#include "../../core/wx_core.h"

void wx_new_rectangle(const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba)
{
    wx_core_create(WX_EL_RECTANGLE, name, x, y, width, height, depth, color_rgba, 0);
}

int wx_edit_rectangle(const char *name, const char *property, ...)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_RECTANGLE) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    va_list args;
    va_start(args, property);
    int status = wx_core_edit_property(element, property, args);
    va_end(args);
    return status;
}

int wx_remove_rectangle(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_RECTANGLE) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    return wx_core_remove(name);
}
