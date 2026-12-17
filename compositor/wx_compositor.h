/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPOSITOR_H
#define WX_COMPOSITOR_H

#include <stdint.h>

uint32_t wx_compositor_now_ms(void);
void wx_compositor_update_input(void);
int wx_compositor_drag_active(void);

#endif
