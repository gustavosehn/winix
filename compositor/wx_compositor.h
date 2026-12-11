/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPOSITOR_H
#define WX_COMPOSITOR_H

#include <stdint.h>

uint32_t wx_compositor_now_ms(void);
int wx_compositor_mouse_x(void);
int wx_compositor_mouse_y(void);
int wx_compositor_mouse_left_down(void);
int wx_compositor_mouse_right_down(void);
int wx_compositor_mouse_middle_down(void);

#endif
