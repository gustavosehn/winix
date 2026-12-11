/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../../core/wx_core.h"

#define STBTT_malloc(x, u) wx_core_alloc(x)
#define STBTT_free(x, u) wx_core_free(x)
#define STB_TRUETYPE_IMPLEMENTATION
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "stb_truetype.h"
