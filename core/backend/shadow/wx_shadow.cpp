/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_shadow.h"

static int wx_shadow_max_radius(const wx_element *element)
{
    int result = 0;
    for (int i = 0; i < 4; i++) {
        int clamped = wx_raster_clamp_radius(element->border_radius[i], element->width, element->height);
        if (clamped > result) {
            result = clamped;
        }
    }
    return result;
}

static void wx_shadow_blur_pass(uint32_t *buffer, uint32_t *temp, int width, int height, int radius)
{
    int window = 2 * radius + 1;
    for (int y = 0; y < height; y++) {
        uint32_t *row = buffer + y * width;
        uint32_t *out_row = temp + y * width;
        uint32_t sum_rb = 0;
        uint32_t sum_green = 0;
        uint32_t sum_alpha = 0;
        for (int offset = -radius; offset <= radius; offset++) {
            int index = offset < 0 ? 0 : (offset >= width ? width - 1 : offset);
            uint32_t pixel = row[index];
            sum_rb += pixel & 0x00FF00FFU;
            sum_green += (pixel >> 8) & 0xFFU;
            sum_alpha += (pixel >> 24) & 0xFFU;
        }
        for (int x = 0; x < width; x++) {
            uint32_t red = (((sum_rb >> 16) & 0xFFFFU) + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t blue = ((sum_rb & 0xFFFFU) + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t green = (sum_green + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t alpha = (sum_alpha + (uint32_t)(window / 2)) / (uint32_t)window;
            if (red > 255U) {
                red = 255U;
            }
            if (green > 255U) {
                green = 255U;
            }
            if (blue > 255U) {
                blue = 255U;
            }
            if (alpha > 255U) {
                alpha = 255U;
            }
            out_row[x] = (alpha << 24) | (red << 16) | (green << 8) | blue;
            int out_index = x - radius < 0 ? 0 : (x - radius >= width ? width - 1 : x - radius);
            int in_index = x + radius + 1 < 0 ? 0 : (x + radius + 1 >= width ? width - 1 : x + radius + 1);
            uint32_t outgoing = row[out_index];
            uint32_t incoming = row[in_index];
            sum_rb = sum_rb - (outgoing & 0x00FF00FFU) + (incoming & 0x00FF00FFU);
            sum_green = sum_green - ((outgoing >> 8) & 0xFFU) + ((incoming >> 8) & 0xFFU);
            sum_alpha = sum_alpha - ((outgoing >> 24) & 0xFFU) + ((incoming >> 24) & 0xFFU);
        }
    }
    for (int x = 0; x < width; x++) {
        uint32_t sum_rb = 0;
        uint32_t sum_green = 0;
        uint32_t sum_alpha = 0;
        for (int offset = -radius; offset <= radius; offset++) {
            int index = offset < 0 ? 0 : (offset >= height ? height - 1 : offset);
            uint32_t pixel = temp[index * width + x];
            sum_rb += pixel & 0x00FF00FFU;
            sum_green += (pixel >> 8) & 0xFFU;
            sum_alpha += (pixel >> 24) & 0xFFU;
        }
        for (int y = 0; y < height; y++) {
            uint32_t red = (((sum_rb >> 16) & 0xFFFFU) + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t green = (sum_green + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t blue = ((sum_rb & 0xFFFFU) + (uint32_t)(window / 2)) / (uint32_t)window;
            uint32_t alpha = (sum_alpha + (uint32_t)(window / 2)) / (uint32_t)window;
            if (red > 255U) {
                red = 255U;
            }
            if (green > 255U) {
                green = 255U;
            }
            if (blue > 255U) {
                blue = 255U;
            }
            if (alpha > 255U) {
                alpha = 255U;
            }
            buffer[y * width + x] = (alpha << 24) | (red << 16) | (green << 8) | blue;
            int out_index = y - radius < 0 ? 0 : (y - radius >= height ? height - 1 : y - radius);
            int in_index = y + radius + 1 < 0 ? 0 : (y + radius + 1 >= height ? height - 1 : y + radius + 1);
            uint32_t outgoing = temp[out_index * width + x];
            uint32_t incoming = temp[in_index * width + x];
            sum_rb = sum_rb - (outgoing & 0x00FF00FFU) + (incoming & 0x00FF00FFU);
            sum_green = sum_green - ((outgoing >> 8) & 0xFFU) + ((incoming >> 8) & 0xFFU);
            sum_alpha = sum_alpha - ((outgoing >> 24) & 0xFFU) + ((incoming >> 24) & 0xFFU);
        }
    }
}

static int wx_shadow_key_matches(const wx_element *element)
{
    if (!element->shadow_generated || element->shadow_slice == 0) {
        return 0;
    }
    if (element->shadow_key_blur != element->shadow_blur || element->shadow_key_color != element->shadow_color) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        if (element->shadow_key_radius[i] != element->border_radius[i]) {
            return 0;
        }
    }
    return 1;
}

static int wx_shadow_generate(wx_element *element)
{
    int radius = wx_shadow_max_radius(element);
    int box = 2 * radius + 16;
    int pad = element->shadow_blur * 2;
    int size = box + 2 * pad;
    if (size <= 0 || size > 1024) {
        return 0;
    }
    uint32_t *canvas = (uint32_t *)wx_core_alloc((size_t)size * (size_t)size * sizeof(uint32_t));
    if (canvas == 0) {
        return 0;
    }
    for (int i = 0; i < size * size; i++) {
        canvas[i] = 0U;
    }
    uint32_t red = (element->shadow_color >> 24) & 0xFFU;
    uint32_t green = (element->shadow_color >> 16) & 0xFFU;
    uint32_t blue = (element->shadow_color >> 8) & 0xFFU;
    uint32_t alpha = element->shadow_color & 0xFFU;
    uint32_t pixel = (alpha << 24) | (red << 16) | (green << 8) | blue;
    int radii[4];
    for (int i = 0; i < 4; i++) {
        radii[i] = element->border_radius[i];
    }
    for (int py = pad; py < pad + box; py++) {
        for (int px = pad; px < pad + box; px++) {
            if (wx_raster_point_in_rounded(px, py, pad, pad, box, box, radii)) {
                canvas[py * size + px] = pixel;
            }
        }
    }
    if (element->shadow_blur > 0) {
        uint32_t *temp = (uint32_t *)wx_core_alloc((size_t)size * (size_t)size * sizeof(uint32_t));
        if (temp != 0) {
            wx_shadow_blur_pass(canvas, temp, size, size, element->shadow_blur);
            wx_core_free(temp);
        }
    }
    wx_core_free(element->shadow_slice);
    element->shadow_slice = canvas;
    element->shadow_slice_width = size;
    element->shadow_slice_height = size;
    element->shadow_key_blur = element->shadow_blur;
    element->shadow_key_color = element->shadow_color;
    for (int i = 0; i < 4; i++) {
        element->shadow_key_radius[i] = element->border_radius[i];
    }
    element->shadow_last_gen_ms = wx_compositor_now_ms();
    element->shadow_generated = 1;
    return 1;
}

static int wx_shadow_ensure_slice(wx_element *element)
{
    if (wx_shadow_key_matches(element)) {
        return 1;
    }
    uint32_t now = wx_compositor_now_ms();
    if (element->shadow_generated && (uint32_t)(now - element->shadow_last_gen_ms) < 500U) {
        return element->shadow_slice != 0;
    }
    return wx_shadow_generate(element);
}

static int wx_shadow_map_axis(int position, int dst_start, int dst_size, int corner, int src_size)
{
    int left_src = corner;
    int right_src = corner;
    int middle_src = src_size - left_src - right_src;
    if (middle_src < 1) {
        middle_src = 1;
    }
    int left_dst = corner;
    if (left_dst * 2 > dst_size) {
        left_dst = dst_size / 2;
    }
    int right_dst = left_dst;
    int middle_dst = dst_size - left_dst - right_dst;
    int offset = position - dst_start;
    if (offset < left_dst) {
        if (left_dst <= 0) {
            return 0;
        }
        return offset * left_src / left_dst;
    }
    if (offset >= dst_size - right_dst) {
        int right_offset = offset - (dst_size - right_dst);
        if (right_dst <= 0) {
            return src_size - 1;
        }
        return src_size - right_src + right_offset * right_src / right_dst;
    }
    if (middle_dst <= 0) {
        return left_src;
    }
    return left_src + (offset - left_dst) * middle_src / middle_dst;
}

void wx_shadow_draw(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *clip, int abs_x, int abs_y)
{
    if (!element->has_shadow) {
        return;
    }
    if (!wx_shadow_ensure_slice(element)) {
        return;
    }
    uint32_t *slice = (uint32_t *)element->shadow_slice;
    int slice_width = element->shadow_slice_width;
    int slice_height = element->shadow_slice_height;
    int pad = element->shadow_blur * 2;
    int radius = wx_shadow_max_radius(element);
    int corner = pad + radius;
    int dst_x = abs_x + element->shadow_offset_x - element->shadow_spread - pad;
    int dst_y = abs_y + element->shadow_offset_y - element->shadow_spread - pad;
    int dst_width = element->width + 2 * element->shadow_spread + 2 * pad;
    int dst_height = element->height + 2 * element->shadow_spread + 2 * pad;
    if (dst_width <= 0 || dst_height <= 0) {
        return;
    }
    int x0 = dst_x > clip->x ? dst_x : clip->x;
    int y0 = dst_y > clip->y ? dst_y : clip->y;
    int x1 = dst_x + dst_width < clip->x + clip->width ? dst_x + dst_width : clip->x + clip->width;
    int y1 = dst_y + dst_height < clip->y + clip->height ? dst_y + dst_height : clip->y + clip->height;
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > framebuffer_width) {
        x1 = framebuffer_width;
    }
    if (y1 > framebuffer_height) {
        y1 = framebuffer_height;
    }
    uint32_t opacity = (uint32_t)element->opacity;
    for (int py = y0; py < y1; py++) {
        int src_y = wx_shadow_map_axis(py, dst_y, dst_height, corner, slice_height);
        if (src_y < 0) {
            src_y = 0;
        }
        if (src_y >= slice_height) {
            src_y = slice_height - 1;
        }
        for (int px = x0; px < x1; px++) {
            if (!wx_raster_point_in_clip(clip, px, py)) {
                continue;
            }
            int src_x = wx_shadow_map_axis(px, dst_x, dst_width, corner, slice_width);
            if (src_x < 0) {
                src_x = 0;
            }
            if (src_x >= slice_width) {
                src_x = slice_width - 1;
            }
            uint32_t texel = slice[src_y * slice_width + src_x];
            uint32_t alpha = ((texel >> 24) & 0xFFU) * opacity / 255U;
            if (alpha == 0U) {
                continue;
            }
            uint32_t color = (((texel >> 16) & 0xFFU) << 24) | (((texel >> 8) & 0xFFU) << 16) | ((texel & 0xFFU) << 8) | alpha;
            wx_raster_blend_pixel(framebuffer, framebuffer_width, px, py, color);
        }
    }
}

void wx_shadow_dispose(wx_element *element)
{
    if (element == 0) {
        return;
    }
    wx_core_free(element->shadow_slice);
    element->shadow_slice = 0;
    element->shadow_slice_width = 0;
    element->shadow_slice_height = 0;
    element->shadow_generated = 0;
}
