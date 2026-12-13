/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../../api/c/wx.h"
#include "../../core/wx_core.h"

void wx_new_text(const char *name, int x, int y, int depth, const char *font_path, int font_size, uint32_t color_rgba, const char *text)
{
    int status = wx_core_create(WX_EL_TEXT, name, x, y, 0, 0, depth, color_rgba, 0);
    if (status != WX_OK) {
        return;
    }
    wx_element *element = wx_core_find(name);
    if (element != 0) {
        element->font_path = wx_core_copy_string(font_path);
        element->text = wx_core_copy_string(text);
        element->font_size = font_size;
    }
}

int wx_edit_text(const char *name, const char *property, ...)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_TEXT) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    va_list args;
    va_start(args, property);
    int status = wx_core_edit_property(element, property, args);
    va_end(args);
    return status;
}

int wx_remove_text(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (element->type != WX_EL_TEXT) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    return wx_core_remove(name);
}
