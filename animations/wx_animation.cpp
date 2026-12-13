/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../api/c/wx.h"
#include "wx_animation.h"

void wx_new_keyframe(const char *target, const char *name, int inherit_children, int origin_center, const char *property, int use_current, double start_value, double end_value, int duration_ms, int easing)
{
    (void)target;
    (void)name;
    (void)inherit_children;
    (void)origin_center;
    (void)property;
    (void)use_current;
    (void)start_value;
    (void)end_value;
    (void)duration_ms;
    (void)easing;
}

void wx_keyframe_after(const char *target, const char *name, int action)
{
    (void)target;
    (void)name;
    (void)action;
}

void wx_keyframe_cancel(const char *target, const char *name)
{
    (void)target;
    (void)name;
}

void wx_animation_update(void)
{
}
