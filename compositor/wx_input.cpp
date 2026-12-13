/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../api/c/wx.h"
#include "../core/wx_core.h"
#include "globals.h"

int wx_just_pressed(const char *name)
{
    (void)name;
    return 0;
}

int wx_is_pressed(const char *name)
{
    (void)name;
    return 0;
}

int wx_just_released(const char *name)
{
    (void)name;
    return 0;
}

int wx_is_released(const char *name)
{
    (void)name;
    return 0;
}

int wx_is_hovered(const char *name)
{
    (void)name;
    return 0;
}

int wx_just_entered(const char *name)
{
    (void)name;
    return 0;
}

int wx_just_left(const char *name)
{
    (void)name;
    return 0;
}

int wx_get_mouse_x(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return 0;
    }
    return mouse_x - wx_core_absolute_x(element);
}

int wx_get_mouse_y(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return 0;
    }
    return mouse_y - wx_core_absolute_y(element);
}

int wx_key_down(const char *key)
{
    (void)key;
    return 0;
}

int wx_key_just_pressed(const char *key)
{
    (void)key;
    return 0;
}

int wx_key_just_released(const char *key)
{
    (void)key;
    return 0;
}
