/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdarg.h>

#include "../../api/c/wx.h"
#include "wx_text.h"
#include "stb_truetype.h"

static int wx_text_length(const char *text)
{
    int length = 0;
    while (text[length] != '\0') {
        length++;
    }
    return length;
}

static char *wx_text_copy(const char *text)
{
    int length = wx_text_length(text);
    char *copy = (char *)wx_core_alloc((size_t)length + 1U);
    if (copy == 0) {
        return 0;
    }
    for (int i = 0; i < length; i++) {
        copy[i] = text[i];
    }
    copy[length] = '\0';
    return copy;
}

static int wx_text_decode_utf8(const char *text, int *out_codepoint)
{
    unsigned char first = (unsigned char)text[0];
    if (first < 0x80) {
        *out_codepoint = first;
        return 1;
    }
    unsigned char second = (unsigned char)text[1];
    if ((first & 0xE0) == 0xC0 && (second & 0xC0) == 0x80) {
        int codepoint = ((first & 0x1F) << 6) | (second & 0x3F);
        if (codepoint >= 0x80) {
            *out_codepoint = codepoint;
            return 2;
        }
    }
    if ((first & 0xF0) == 0xE0 && (second & 0xC0) == 0x80) {
        unsigned char third = (unsigned char)text[2];
        if ((third & 0xC0) == 0x80) {
            *out_codepoint = ((first & 0x0F) << 12) | ((second & 0x3F) << 6) | (third & 0x3F);
            return 3;
        }
    }
    if ((first & 0xF8) == 0xF0 && (second & 0xC0) == 0x80) {
        unsigned char third = (unsigned char)text[2];
        unsigned char fourth = (unsigned char)text[3];
        if ((third & 0xC0) == 0x80 && (fourth & 0xC0) == 0x80) {
            *out_codepoint = ((first & 0x07) << 18) | ((second & 0x3F) << 12) | ((third & 0x3F) << 6) | (fourth & 0x3F);
            return 4;
        }
    }
    *out_codepoint = '?';
    return 1;
}

static float wx_text_advance(stbtt_fontinfo *font, int previous, int glyph, float scale)
{
    int advance_width = 0;
    int left_side_bearing = 0;
    stbtt_GetGlyphHMetrics(font, glyph, &advance_width, &left_side_bearing);
    float width = advance_width * scale;
    if (previous >= 0) {
        width += stbtt_GetGlyphKernAdvance(font, previous, glyph) * scale;
    }
    return width;
}

static int wx_text_glyph_index(stbtt_fontinfo *font, int codepoint)
{
    int glyph = stbtt_FindGlyphIndex(font, codepoint);
    if (glyph == 0) {
        glyph = stbtt_FindGlyphIndex(font, '?');
    }
    return glyph;
}

void wx_text_refresh_metrics(wx_element *element)
{
    if (element == 0) {
        return;
    }
    if (element->font == 0 || element->text == 0 || element->font_size <= 0) {
        element->width = 0;
        element->height = 0;
        return;
    }
    stbtt_fontinfo *font = (stbtt_fontinfo *)element->font;
    float scale = stbtt_ScaleForPixelHeight(font, (float)element->font_size);
    float pen = 0.0f;
    int previous = -1;
    const char *cursor = element->text;
    while (*cursor != '\0') {
        int codepoint = 0;
        int advance_bytes = wx_text_decode_utf8(cursor, &codepoint);
        int glyph = wx_text_glyph_index(font, codepoint);
        pen += wx_text_advance(font, previous, glyph, scale);
        previous = glyph;
        cursor += advance_bytes;
    }
    element->width = (int)(pen + 0.5f);
    if (element->width <= 0 && pen > 0.0f) {
        element->width = 1;
    }
    element->height = element->font_size;
}

struct wx_glyph_cache_entry {
    int glyph;
    int font_size;
    unsigned char *bitmap;
    int width;
    int height;
    int offset_x;
    int offset_y;
};

static wx_glyph_cache_entry *wx_text_cache_find(wx_element *element, int glyph, int font_size)
{
    wx_glyph_cache_entry *cache = (wx_glyph_cache_entry *)element->glyph_cache;
    for (int i = 0; i < element->glyph_cache_count; i++) {
        if (cache[i].glyph == glyph && cache[i].font_size == font_size) {
            return &cache[i];
        }
    }
    return 0;
}

static wx_glyph_cache_entry *wx_text_cache_insert(wx_element *element, int glyph, int font_size, unsigned char *bitmap, int width, int height, int offset_x, int offset_y)
{
    if (element->glyph_cache_count >= element->glyph_cache_capacity) {
        int new_capacity = element->glyph_cache_capacity > 0 ? element->glyph_cache_capacity * 2 : 8;
        wx_glyph_cache_entry *next = (wx_glyph_cache_entry *)wx_core_alloc((size_t)new_capacity * sizeof(wx_glyph_cache_entry));
        if (next == 0) {
            return 0;
        }
        wx_glyph_cache_entry *old = (wx_glyph_cache_entry *)element->glyph_cache;
        for (int i = 0; i < element->glyph_cache_count; i++) {
            next[i] = old[i];
        }
        wx_core_free(old);
        element->glyph_cache = next;
        element->glyph_cache_capacity = new_capacity;
    }
    wx_glyph_cache_entry *cache = (wx_glyph_cache_entry *)element->glyph_cache;
    wx_glyph_cache_entry *entry = &cache[element->glyph_cache_count];
    element->glyph_cache_count++;
    entry->glyph = glyph;
    entry->font_size = font_size;
    entry->bitmap = bitmap;
    entry->width = width;
    entry->height = height;
    entry->offset_x = offset_x;
    entry->offset_y = offset_y;
    return entry;
}

void wx_text_dispose(wx_element *element)
{
    if (element == 0) {
        return;
    }
    wx_glyph_cache_entry *cache = (wx_glyph_cache_entry *)element->glyph_cache;
    for (int i = 0; i < element->glyph_cache_count; i++) {
        wx_core_free(cache[i].bitmap);
    }
    wx_core_free(cache);
    element->glyph_cache = 0;
    element->glyph_cache_count = 0;
    element->glyph_cache_capacity = 0;
    wx_core_free(element->font);
    wx_core_free(element->font_data);
    wx_core_free(element->text);
    element->font = 0;
    element->font_data = 0;
    element->text = 0;
}

void wx_text_draw(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *clip, int origin_x, int origin_y)
{
    if (element == 0 || element->font == 0 || element->text == 0 || element->font_size <= 0) {
        return;
    }
    int abs_x = wx_core_absolute_x(element) - origin_x;
    int abs_y = wx_core_absolute_y(element) - origin_y;
    if (clip != 0 && (abs_x + element->width <= clip->x || abs_y + element->height <= clip->y || abs_x >= clip->x + clip->width || abs_y >= clip->y + clip->height)) {
        return;
    }
    stbtt_fontinfo *font = (stbtt_fontinfo *)element->font;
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
    int previous = -1;
    const char *cursor = element->text;
    while (*cursor != '\0') {
        int codepoint = 0;
        int advance_bytes = wx_text_decode_utf8(cursor, &codepoint);
        int glyph = wx_text_glyph_index(font, codepoint);
        int bitmap_width = 0;
        int bitmap_height = 0;
        int offset_x = 0;
        int offset_y = 0;
        unsigned char *bitmap = 0;
        bool bitmap_cached = false;
        int box_x0 = 0;
        int box_y0 = 0;
        int box_x1 = 0;
        int box_y1 = 0;
        stbtt_GetGlyphBitmapBox(font, glyph, scale, scale, &box_x0, &box_y0, &box_x1, &box_y1);
        int glyph_left = abs_x + (int)(pen + 0.5f) + box_x0;
        int glyph_top = baseline - box_y1;
        bool glyph_visible = clip == 0 || (glyph_left + (box_x1 - box_x0) > clip->x && glyph_top + (box_y1 - box_y0) > clip->y && glyph_left < clip->x + clip->width && glyph_top < clip->y + clip->height);
        if (glyph_visible) {
            wx_glyph_cache_entry *entry = wx_text_cache_find(element, glyph, element->font_size);
            if (entry != 0) {
                bitmap = entry->bitmap;
                bitmap_width = entry->width;
                bitmap_height = entry->height;
                offset_x = entry->offset_x;
                offset_y = entry->offset_y;
                bitmap_cached = true;
            } else {
                bitmap = stbtt_GetGlyphBitmap(font, scale, scale, glyph, &bitmap_width, &bitmap_height, &offset_x, &offset_y);
                if (bitmap != 0) {
                    wx_glyph_cache_entry *inserted = wx_text_cache_insert(element, glyph, element->font_size, bitmap, bitmap_width, bitmap_height, offset_x, offset_y);
                    bitmap_cached = inserted != 0;
                }
            }
        }
        if (bitmap != 0 && bitmap_width > 0 && bitmap_height > 0) {
            int origin_x = abs_x + (int)(pen + 0.5f) + offset_x;
            int origin_y = baseline + offset_y;
            for (int row = 0; row < bitmap_height; row++) {
                int screen_y = origin_y + row;
                if (screen_y < 0 || screen_y >= framebuffer_height) {
                    continue;
                }
                if (clip != 0 && (screen_y < clip->y || screen_y >= clip->y + clip->height)) {
                    continue;
                }
                for (int col = 0; col < bitmap_width; col++) {
                    int screen_x = origin_x + col;
                    if (screen_x < 0 || screen_x >= framebuffer_width) {
                        continue;
                    }
                    if (clip != 0 && (screen_x < clip->x || screen_x >= clip->x + clip->width)) {
                        continue;
                    }
                    if (!wx_raster_point_in_clip(clip, screen_x, screen_y)) {
                        continue;
                    }
                    uint32_t glyph_alpha = bitmap[row * bitmap_width + col];
                    uint32_t alpha = glyph_alpha * color_alpha / 255U;
                    if (alpha == 0U) {
                        continue;
                    }
                    uint32_t *pixel = &framebuffer[screen_y * framebuffer_width + screen_x];
                    if (alpha >= 255U) {
                        *pixel = 0xFF000000U | (red << 16) | (green << 8) | blue;
                    } else {
                        uint32_t dst = *pixel;
                        uint32_t inverse = 255U - alpha;
                        uint32_t out_red = (red * alpha + ((dst >> 16) & 0xFFU) * inverse) / 255U;
                        uint32_t out_green = (green * alpha + ((dst >> 8) & 0xFFU) * inverse) / 255U;
                        uint32_t out_blue = (blue * alpha + (dst & 0xFFU) * inverse) / 255U;
                        uint32_t dst_alpha = (dst >> 24) & 0xFFU;
                        uint32_t out_alpha = alpha + (dst_alpha * inverse) / 255U;
                        *pixel = (out_alpha << 24) | (out_red << 16) | (out_green << 8) | out_blue;
                    }
                }
            }
            if (!bitmap_cached) {
                wx_core_free(bitmap);
            }
        }
        pen += wx_text_advance(font, previous, glyph, scale);
        previous = glyph;
        cursor += advance_bytes;
    }
}

void wx_new_text(const char *name, int x, int y, int depth, const char *font_path, int font_size, uint32_t color_rgba, const char *text)
{
    if (font_path == 0 || text == 0) {
        return;
    }
    void *raw_data = 0;
    size_t raw_size = 0;
    if (wx_core_read_file(font_path, &raw_data, &raw_size) != WX_OK) {
        return;
    }
    stbtt_fontinfo *font = (stbtt_fontinfo *)wx_core_alloc(sizeof(stbtt_fontinfo));
    if (font == 0) {
        wx_core_free(raw_data);
        return;
    }
    int offset = stbtt_GetFontOffsetForIndex((const unsigned char *)raw_data, 0);
    if (!stbtt_InitFont(font, (const unsigned char *)raw_data, offset)) {
        wx_core_free(font);
        wx_core_free(raw_data);
        return;
    }
    char *content = wx_text_copy(text);
    if (content == 0) {
        wx_core_free(font);
        wx_core_free(raw_data);
        return;
    }
    if (wx_core_create(WX_ELEMENT_TEXT, name, x, y, 0, 0, depth, color_rgba, 0) != WX_OK) {
        wx_core_free(font);
        wx_core_free(raw_data);
        wx_core_free(content);
        return;
    }
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        wx_core_free(font);
        wx_core_free(raw_data);
        wx_core_free(content);
        return;
    }
    element->font = font;
    element->font_data = raw_data;
    element->text = content;
    element->font_size = font_size > 0 ? font_size : 16;
    wx_text_refresh_metrics(element);
    wx_core_mark_element_dirty(element);
}

int wx_edit_text(const char *name, const char *property, ...)
{
    wx_element *element = wx_core_find(name);
    if (element == 0 || element->type != WX_ELEMENT_TEXT) {
        return WX_ERR_NOT_FOUND;
    }
    va_list args;
    va_start(args, property);
    int status = wx_core_edit(name, property, args);
    va_end(args);
    return status;
}

int wx_remove_text(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0 || element->type != WX_ELEMENT_TEXT) {
        return WX_ERR_NOT_FOUND;
    }
    (void)element;
    return wx_core_remove(name);
}
