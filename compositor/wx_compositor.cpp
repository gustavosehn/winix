/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../api/c/wx.h"
#include "../core/wx_core.h"
#include "wx_compositor.h"

static uint32_t wx_now_ms_value = 0U;

uint32_t wx_compositor_now_ms(void)
{
    return wx_now_ms_value;
}

void wx_compositor_update_input(void)
{
}

int wx_init(const wx_init_config_t *config)
{
    wx_now_ms_value = 0U;
    return wx_core_init(config);
}

int wx_tick(uint32_t now_ms)
{
    if (!wx_core_is_initialized()) {
        return WX_ERR_NOT_INITIALIZED;
    }
    wx_now_ms_value = now_ms;
    wx_compositor_update_input();
    return wx_core_render();
}

void wx_shutdown(void)
{
    wx_core_shutdown();
    wx_now_ms_value = 0U;
}

int wx_get_screen_width(void)
{
    return wx_core_screen_width();
}

int wx_get_screen_height(void)
{
    return wx_core_screen_height();
}
