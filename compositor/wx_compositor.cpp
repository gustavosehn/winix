/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_compositor.h"

#include "globals.h"
#include "../core/wx_core.h"

static uint32_t wx_now_ms_value = 0U;
static int wx_mouse_x_value = 0;
static int wx_mouse_y_value = 0;
static int wx_mouse_left_down_value = 0;
static int wx_mouse_right_down_value = 0;
static int wx_mouse_middle_down_value = 0;

uint32_t wx_compositor_now_ms(void)
{
    return wx_now_ms_value;
}

int wx_compositor_mouse_x(void)
{
    return wx_mouse_x_value;
}

int wx_compositor_mouse_y(void)
{
    return wx_mouse_y_value;
}

int wx_compositor_mouse_left_down(void)
{
    return wx_mouse_left_down_value;
}

int wx_compositor_mouse_right_down(void)
{
    return wx_mouse_right_down_value;
}

int wx_compositor_mouse_middle_down(void)
{
    return wx_mouse_middle_down_value;
}

int wx_init(const wx_init_config_t *config)
{
    int status = wx_core_init(config);
    if (status == WX_OK) {
        wx_now_ms_value = 0U;
        wx_mouse_x_value = mouse_x;
        wx_mouse_y_value = mouse_y;
        wx_mouse_left_down_value = mouse_left_down;
        wx_mouse_right_down_value = mouse_right_down;
        wx_mouse_middle_down_value = mouse_middle_down;
    }
    return status;
}

int wx_tick(uint32_t now_ms)
{
    if (!wx_core_is_initialized()) {
        return WX_ERR_NOT_INITIALIZED;
    }
    wx_now_ms_value = now_ms;
    wx_mouse_x_value = mouse_x;
    wx_mouse_y_value = mouse_y;
    wx_mouse_left_down_value = mouse_left_down;
    wx_mouse_right_down_value = mouse_right_down;
    wx_mouse_middle_down_value = mouse_middle_down;
    return wx_core_render();
}

void wx_shutdown(void)
{
    wx_core_shutdown();
    wx_now_ms_value = 0U;
    wx_mouse_x_value = 0;
    wx_mouse_y_value = 0;
    wx_mouse_left_down_value = 0;
    wx_mouse_right_down_value = 0;
    wx_mouse_middle_down_value = 0;
}
