/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_font.h"

#include "stb_truetype.h"

int wx_text_font_load(wx_element *element)
{
    if (element == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    if (element->font != 0) {
        return WX_OK;
    }
    if (element->font_path == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    const wx_init_config_t *config = wx_core_config();
    if (config == 0 || config->read_file == 0 || config->free_fn == 0) {
        return WX_ERR_UNSUPPORTED;
    }
    void *raw = 0;
    size_t raw_size = 0;
    config->read_file(element->font_path, &raw, &raw_size);
    if (raw == 0 || raw_size == 0) {
        return WX_ERR_NOT_FOUND;
    }
    stbtt_fontinfo *font = (stbtt_fontinfo *)wx_core_alloc(sizeof(stbtt_fontinfo));
    if (font == 0) {
        config->free_fn(raw);
        return WX_ERR_INVALID_ARGUMENT;
    }
    int offset = stbtt_GetFontOffsetForIndex((const unsigned char *)raw, 0);
    if (offset < 0 || !stbtt_InitFont(font, (const unsigned char *)raw, offset)) {
        wx_core_free(font);
        config->free_fn(raw);
        return WX_ERR_INVALID_ARGUMENT;
    }
    element->font = font;
    element->font_data = raw;
    return WX_OK;
}
