/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>

#include "../../api/c/wx.h"
#include "../../core/wx_core.h"
#include "wx_font.h"
#include "wx_text.h"

#define STBTT_malloc(size, user_data) wx_core_alloc(size)
#define STBTT_free(ptr, user_data) wx_core_free(ptr)
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

struct wx_glyph_entry {
    int codepoint;
    int font_size;
    unsigned char *bitmap;
    int width;
    int height;
    int offset_x;
    int offset_y;
    float advance;
};

static int wx_text_decode_utf8(const char *text, int *out_codepoint)
{
    unsigned char first = (unsigned char)text[0];
    if (first < 0x80) {
        *out_codepoint = first;
        return 1;
    }
    if ((first & 0xE0) == 0xC0 && text[1] != '\0') {
        *out_codepoint = ((first & 0x1F) << 6) | ((unsigned char)text[1] & 0x3F);
        return 2;
    }
    if ((first & 0xF0) == 0xE0 && text[1] != '\0' && text[2] != '\0') {
        *out_codepoint = ((first & 0x0F) << 12) | (((unsigned char)text[1] & 0x3F) << 6) | ((unsigned char)text[2] & 0x3F);
        return 3;
    }
    if ((first & 0xF8) == 0xF0 && text[1] != '\0' && text[2] != '\0' && text[3] != '\0') {
        *out_codepoint = ((first & 0x07) << 18) | (((unsigned char)text[1] & 0x3F) << 12) | (((unsigned char)text[2] & 0x3F) << 6) | ((unsigned char)text[3] & 0x3F);
        return 4;
    }
    *out_codepoint = first;
    return 1;
}

static wx_glyph_entry *wx_text_cache_find(wx_element *element, int codepoint, int font_size)
{
    wx_glyph_entry *entries = (wx_glyph_entry *)element->glyph_cache;
    for (int i = 0; i < element->glyph_cache_count; i++) {
        if (entries[i].codepoint == codepoint && entries[i].font_size == font_size) {
            return &entries[i];
        }
    }
    return 0;
}

static wx_glyph_entry *wx_text_cache_insert(wx_element *element, int codepoint, int font_size, unsigned char *bitmap, int width, int height, int offset_x, int offset_y, float advance)
{
    if (element->glyph_cache_count >= element->glyph_cache_capacity) {
        int new_capacity = element->glyph_cache_capacity > 0 ? element->glyph_cache_capacity * 2 : 16;
        wx_glyph_entry *next = (wx_glyph_entry *)wx_core_realloc(element->glyph_cache, (size_t)new_capacity * sizeof(wx_glyph_entry));
        if (next == 0) {
            return 0;
        }
        element->glyph_cache = next;
        element->glyph_cache_capacity = new_capacity;
    }
    wx_glyph_entry *entries = (wx_glyph_entry *)element->glyph_cache;
    wx_glyph_entry *entry = &entries[element->glyph_cache_count++];
    entry->codepoint = codepoint;
    entry->font_size = font_size;
    entry->bitmap = bitmap;
    entry->width = width;
    entry->height = height;
    entry->offset_x = offset_x;
    entry->offset_y = offset_y;
    entry->advance = advance;
    return entry;
}

static void wx_text_measure(wx_element *element)
{
    if (element == 0 || element->text == 0 || element->font_size <= 0) {
        return;
    }
    if (wx_text_font_load(element) != WX_OK) {
        return;
    }
    stbtt_fontinfo *font = (stbtt_fontinfo *)element->font;
    float scale = stbtt_ScaleForPixelHeight(font, (float)element->font_size);
    int ascent = 0;
    int descent = 0;
    int line_gap = 0;
    stbtt_GetFontVMetrics(font, &ascent, &descent, &line_gap);
    float pen = 0.0f;
    int previous_glyph = -1;
    const char *cursor = element->text;
    while (*cursor != '\0') {
        int codepoint = 0;
        int advance_bytes = wx_text_decode_utf8(cursor, &codepoint);
        int glyph = stbtt_FindGlyphIndex(font, codepoint);
        int advance_width = 0;
        int left_side_bearing = 0;
        stbtt_GetGlyphHMetrics(font, glyph, &advance_width, &left_side_bearing);
        float advance = (float)advance_width * scale;
        if (previous_glyph >= 0) {
            advance += (float)stbtt_GetGlyphKernAdvance(font, previous_glyph, glyph) * scale;
        }
        pen += advance;
        previous_glyph = glyph;
        cursor += advance_bytes;
    }
    int measured_width = (int)(pen + 0.5f);
    int measured_height = (int)((float)(ascent - descent) * scale + 0.5f);
    if (measured_width != element->width || measured_height != element->height) {
        element->width = measured_width;
        element->height = measured_height;
        wx_core_mark_element_dirty(element);
    }
}

void wx_text_draw(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int origin_x, int origin_y)
{
    if (element == 0 || element->text == 0 || element->font_size <= 0) {
        return;
    }
    if (wx_text_font_load(element) != WX_OK) {
        return;
    }
    wx_text_measure(element);
    stbtt_fontinfo *font = (stbtt_fontinfo *)element->font;
    int abs_x = wx_core_absolute_x(element) - origin_x;
    int abs_y = wx_core_absolute_y(element) - origin_y;
    float scale = stbtt_ScaleForPixelHeight(font, (float)element->font_size);
    int ascent = 0;
    int descent = 0;
    int line_gap = 0;
    stbtt_GetFontVMetrics(font, &ascent, &descent, &line_gap);
    (void)descent;
    (void)line_gap;
    int baseline = abs_y + (int)(ascent * scale + 0.5f);
    uint32_t color = element->color_rgba;
    uint32_t red = (color >> 24) & 0xFFU;
    uint32_t green = (color >> 16) & 0xFFU;
    uint32_t blue = (color >> 8) & 0xFFU;
    uint32_t color_alpha = ((color & 0xFFU) * (uint32_t)element->opacity) / 255U;
    float pen = 0.0f;
    int previous_glyph = -1;
    const char *cursor = element->text;
    while (*cursor != '\0') {
        int codepoint = 0;
        int advance_bytes = wx_text_decode_utf8(cursor, &codepoint);
        int glyph = stbtt_FindGlyphIndex(font, codepoint);
        wx_glyph_entry *entry = wx_text_cache_find(element, codepoint, element->font_size);
        if (entry == 0) {
            int bitmap_width = 0;
            int bitmap_height = 0;
            int offset_x = 0;
            int offset_y = 0;
            unsigned char *bitmap = stbtt_GetGlyphBitmap(font, scale, scale, glyph, &bitmap_width, &bitmap_height, &offset_x, &offset_y);
            if (bitmap != 0) {
                int advance_width = 0;
                int left_side_bearing = 0;
                stbtt_GetGlyphHMetrics(font, glyph, &advance_width, &left_side_bearing);
                (void)left_side_bearing;
                entry = wx_text_cache_insert(element, codepoint, element->font_size, bitmap, bitmap_width, bitmap_height, offset_x, offset_y, (float)advance_width * scale);
                if (entry == 0) {
                    wx_core_free(bitmap);
                }
            }
        }
        if (entry != 0 && entry->bitmap != 0 && entry->width > 0 && entry->height > 0) {
            int origin_x = abs_x + (int)(pen + 0.5f) + entry->offset_x;
            int origin_y = baseline + entry->offset_y;
            for (int row = 0; row < entry->height; row++) {
                int screen_y = origin_y + row;
                if (screen_y < 0 || screen_y >= framebuffer_height) {
                    continue;
                }
                if (screen_y < clip->y || screen_y >= clip->y + clip->height) {
                    continue;
                }
                for (int col = 0; col < entry->width; col++) {
                    int screen_x = origin_x + col;
                    if (screen_x < 0 || screen_x >= framebuffer_width) {
                        continue;
                    }
                    if (screen_x < clip->x || screen_x >= clip->x + clip->width) {
                        continue;
                    }
                    if (!wx_raster_point_in_clip(clip, screen_x, screen_y)) {
                        continue;
                    }
                    uint32_t alpha = (uint32_t)entry->bitmap[row * entry->width + col] * color_alpha / 255U;
                    if (alpha == 0U) {
                        continue;
                    }
                    uint32_t *pixel = &framebuffer[screen_y * framebuffer_width + screen_x];
                    if (alpha >= 255U) {
                        *pixel = 0xFF000000U | (red << 16) | (green << 8) | blue;
                    } else {
                        uint32_t dst = *pixel;
                        uint32_t dst_alpha = (dst >> 24) & 0xFFU;
                        uint32_t inverse = 255U - alpha;
                        uint32_t out_alpha = alpha + (dst_alpha * inverse + 127U) / 255U;
                        uint32_t out_red;
                        uint32_t out_green;
                        uint32_t out_blue;
                        if (dst_alpha == 255U) {
                            out_red = (red * alpha + ((dst >> 16) & 0xFFU) * inverse + 127U) / 255U;
                            out_green = (green * alpha + ((dst >> 8) & 0xFFU) * inverse + 127U) / 255U;
                            out_blue = (blue * alpha + (dst & 0xFFU) * inverse + 127U) / 255U;
                            out_alpha = 255U;
                        } else {
                            uint32_t dst_red = (dst >> 16) & 0xFFU;
                            uint32_t dst_green = (dst >> 8) & 0xFFU;
                            uint32_t dst_blue = dst & 0xFFU;
                            out_red = (red * alpha + (dst_red * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
                            out_green = (green * alpha + (dst_green * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
                            out_blue = (blue * alpha + (dst_blue * dst_alpha * inverse + 127U) / 255U + out_alpha / 2U) / out_alpha;
                            if (out_red > 255U) {
                                out_red = 255U;
                            }
                            if (out_green > 255U) {
                                out_green = 255U;
                            }
                            if (out_blue > 255U) {
                                out_blue = 255U;
                            }
                        }
                        *pixel = (out_alpha << 24) | (out_red << 16) | (out_green << 8) | out_blue;
                    }
                }
            }
        }
        float advance = entry != 0 ? entry->advance : 0.0f;
        if (previous_glyph >= 0) {
            advance += (float)stbtt_GetGlyphKernAdvance(font, previous_glyph, glyph) * scale;
        }
        pen += advance;
        previous_glyph = glyph;
        cursor += advance_bytes;
    }
}

void wx_text_dispose(wx_element *element)
{
    if (element == 0) {
        return;
    }
    wx_glyph_entry *entries = (wx_glyph_entry *)element->glyph_cache;
    for (int i = 0; i < element->glyph_cache_count; i++) {
        wx_core_free(entries[i].bitmap);
    }
    wx_core_free(entries);
    element->glyph_cache = 0;
    element->glyph_cache_count = 0;
    element->glyph_cache_capacity = 0;
    wx_core_free(element->font);
    element->font = 0;
    if (element->font_data != 0) {
        const wx_init_config_t *config = wx_core_config();
        if (config != 0 && config->free_fn != 0) {
            config->free_fn(element->font_data);
        }
        element->font_data = 0;
    }
}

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
        wx_text_measure(element);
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
