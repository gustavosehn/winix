/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_core.h"

#include "backend/wx_raster.h"
#include "../material/text/wx_text.h"

#define WX_MAX_ELEMENTS 480
#define WX_MAX_NAME_LENGTH 128

static wx_element wx_elements[WX_MAX_ELEMENTS];
static int wx_order[WX_MAX_ELEMENTS];
static uint32_t *wx_backbuffer = 0;
static wx_init_config_t wx_config;
static bool wx_initialized = false;
static int wx_screen_width_value = 0;
static int wx_screen_height_value = 0;
static uint32_t wx_next_sequence = 1U;
static bool wx_dirty = false;
static wx_draw_clip wx_dirty_rect;

static bool wx_name_equals(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return false;
        }
        i++;
    }
    return a[i] == b[i];
}

static int wx_name_length(const char *name)
{
    int length = 0;
    while (name[length] != '\0') {
        length++;
    }
    return length;
}

static void wx_mark_dirty(int x, int y, int width, int height)
{
    if (width <= 0 || height <= 0 || wx_screen_width_value <= 0 || wx_screen_height_value <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + width;
    int y1 = y + height;
    if (x1 > wx_screen_width_value) {
        x1 = wx_screen_width_value;
    }
    if (y1 > wx_screen_height_value) {
        y1 = wx_screen_height_value;
    }
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    if (!wx_dirty) {
        wx_dirty_rect.x = x0;
        wx_dirty_rect.y = y0;
        wx_dirty_rect.width = x1 - x0;
        wx_dirty_rect.height = y1 - y0;
        wx_dirty = true;
        return;
    }
    int old_x1 = wx_dirty_rect.x + wx_dirty_rect.width;
    int old_y1 = wx_dirty_rect.y + wx_dirty_rect.height;
    int new_x0 = x0 < wx_dirty_rect.x ? x0 : wx_dirty_rect.x;
    int new_y0 = y0 < wx_dirty_rect.y ? y0 : wx_dirty_rect.y;
    int new_x1 = x1 > old_x1 ? x1 : old_x1;
    int new_y1 = y1 > old_y1 ? y1 : old_y1;
    wx_dirty_rect.x = new_x0;
    wx_dirty_rect.y = new_y0;
    wx_dirty_rect.width = new_x1 - new_x0;
    wx_dirty_rect.height = new_y1 - new_y0;
}

void wx_core_mark_element_dirty(const wx_element *element)
{
    if (element->visible) {
        int grow = 0;
        if (element->type == WX_ELEMENT_RECTANGLE && element->outline_thickness > 0) {
            int expand = element->outline_offset + element->outline_thickness;
            if (expand > 0) {
                grow = expand;
            }
        }
        wx_mark_dirty(element->x - grow, element->y - grow, element->width + 2 * grow, element->height + 2 * grow);
    }
}

static uint32_t wx_effective_color(const wx_element *element)
{
    uint32_t alpha = (element->color_rgba & 0xFFU) * (uint32_t)element->opacity / 255U;
    return (element->color_rgba & 0xFFFFFF00U) | alpha;
}

static uint32_t wx_effective_outline_color(const wx_element *element, uint32_t color_rgba)
{
    uint32_t alpha = (color_rgba & 0xFFU) * (uint32_t)element->opacity / 255U;
    return (color_rgba & 0xFFFFFF00U) | alpha;
}

static void wx_clear_element(wx_element *element)
{
    for (int i = 0; i < WX_MAX_NAME_LENGTH; i++) {
        element->name[i] = '\0';
    }
    element->type = WX_ELEMENT_RECTANGLE;
    element->used = false;
    element->visible = false;
    element->x = 0;
    element->y = 0;
    element->width = 0;
    element->height = 0;
    element->depth = 0;
    element->color_rgba = 0U;
    element->thickness = 0;
    element->sequence = 0U;
    element->border_radius[0] = 0;
    element->border_radius[1] = 0;
    element->border_radius[2] = 0;
    element->border_radius[3] = 0;
    element->opacity = 255;
    element->overflow = WX_OVERFLOW_VISIBLE;
    element->origin = WX_ORIGIN_TOP_LEFT;
    element->scale = 1.0;
    element->rotation = 0.0;
    element->outline_thickness = 0;
    element->outline_angle = 0.0;
    element->outline_color_start = 0U;
    element->outline_color_end = 0U;
    element->outline_offset = 0;
    element->image_pixels = 0;
    element->image_width = 0;
    element->image_height = 0;
    element->font_data = 0;
    element->font = 0;
    element->text = 0;
    element->font_size = 0;
}

void *wx_core_alloc(size_t size)
{
    if (!wx_initialized || wx_config.alloc == 0) {
        return 0;
    }
    return wx_config.alloc(size);
}

void wx_core_free(void *ptr)
{
    if (ptr == 0 || wx_config.free_fn == 0) {
        return;
    }
    wx_config.free_fn(ptr);
}

int wx_core_read_file(const char *path, void **out_data, size_t *out_size)
{
    if (!wx_initialized || wx_config.read_file == 0 || path == 0 || out_data == 0 || out_size == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    *out_data = 0;
    *out_size = 0;
    wx_config.read_file(path, out_data, out_size);
    if (*out_data == 0 || *out_size == 0) {
        return WX_ERR_NOT_FOUND;
    }
    return WX_OK;
}

int wx_core_init(const wx_init_config_t *config)
{
    if (wx_initialized) {
        return WX_OK;
    }
    if (config == 0 || config->alloc == 0 || config->free_fn == 0 || config->flush == 0 || config->width <= 0 || config->height <= 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    int64_t pixels = (int64_t)config->width * (int64_t)config->height;
    if (pixels <= 0 || pixels > (int64_t)0x3FFFFFFFLL) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    uint32_t *backbuffer = (uint32_t *)config->alloc((size_t)pixels * sizeof(uint32_t));
    if (backbuffer == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    for (int64_t i = 0; i < pixels; i++) {
        backbuffer[i] = 0U;
    }
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        wx_clear_element(&wx_elements[i]);
    }
    wx_config = *config;
    wx_backbuffer = backbuffer;
    wx_screen_width_value = config->width;
    wx_screen_height_value = config->height;
    wx_next_sequence = 1U;
    wx_dirty = false;
    wx_dirty_rect.x = 0;
    wx_dirty_rect.y = 0;
    wx_dirty_rect.width = 0;
    wx_dirty_rect.height = 0;
    wx_initialized = true;
    return WX_OK;
}

void wx_core_shutdown(void)
{
    if (wx_initialized && wx_backbuffer != 0 && wx_config.free_fn != 0) {
        wx_config.free_fn(wx_backbuffer);
    }
    wx_backbuffer = 0;
    wx_screen_width_value = 0;
    wx_screen_height_value = 0;
    wx_initialized = false;
    wx_dirty = false;
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        wx_clear_element(&wx_elements[i]);
    }
}

bool wx_core_is_initialized(void)
{
    return wx_initialized;
}

int wx_core_screen_width(void)
{
    return wx_screen_width_value;
}

int wx_core_screen_height(void)
{
    return wx_screen_height_value;
}

int wx_get_screen_width(void)
{
    return wx_screen_width_value;
}

int wx_get_screen_height(void)
{
    return wx_screen_height_value;
}

wx_element *wx_core_find(const char *name)
{
    if (name == 0) {
        return 0;
    }
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        if (wx_elements[i].used && wx_name_equals(wx_elements[i].name, name)) {
            return &wx_elements[i];
        }
    }
    return 0;
}

int wx_core_create(wx_element_type type, const char *name, int x, int y, int width, int height, int depth, uint32_t color_rgba, int thickness)
{
    if (!wx_initialized) {
        return WX_ERR_NOT_INITIALIZED;
    }
    if (name == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    int length = wx_name_length(name);
    if (length <= 0 || length >= WX_MAX_NAME_LENGTH || width < 0 || height < 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    if (wx_core_find(name) != 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        if (!wx_elements[i].used) {
            wx_element *element = &wx_elements[i];
            for (int n = 0; n < WX_MAX_NAME_LENGTH; n++) {
                element->name[n] = '\0';
            }
            for (int n = 0; n < length; n++) {
                element->name[n] = name[n];
            }
            element->type = type;
            element->used = true;
            element->visible = true;
            element->x = x;
            element->y = y;
            element->width = width;
            element->height = height;
            element->depth = depth;
            element->color_rgba = color_rgba;
            element->thickness = thickness;
            element->sequence = wx_next_sequence;
            element->border_radius[0] = 0;
            element->border_radius[1] = 0;
            element->border_radius[2] = 0;
            element->border_radius[3] = 0;
            element->opacity = 255;
            element->overflow = WX_OVERFLOW_VISIBLE;
            element->origin = WX_ORIGIN_TOP_LEFT;
            element->scale = 1.0;
            element->rotation = 0.0;
            element->outline_thickness = 0;
            element->outline_angle = 0.0;
            element->outline_color_start = 0U;
            element->outline_color_end = 0U;
            element->outline_offset = 0;
            element->image_pixels = 0;
            element->image_width = 0;
            element->image_height = 0;
            element->font_data = 0;
            element->font = 0;
            element->text = 0;
            element->font_size = 0;
            wx_next_sequence++;
            wx_core_mark_element_dirty(element);
            return WX_OK;
        }
    }
    return WX_ERR_FULL;
}

int wx_core_remove(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    wx_core_mark_element_dirty(element);
    wx_clear_element(element);
    return WX_OK;
}

int wx_core_render(void)
{
    if (!wx_initialized || wx_backbuffer == 0) {
        return WX_ERR_NOT_INITIALIZED;
    }
    if (!wx_dirty) {
        return WX_OK;
    }
    int count = 0;
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        if (wx_elements[i].used) {
            wx_order[count] = i;
            count++;
        }
    }
    for (int i = 1; i < count; i++) {
        int current = wx_order[i];
        int j = i - 1;
        while (j >= 0) {
            wx_element *a = &wx_elements[wx_order[j]];
            wx_element *b = &wx_elements[current];
            bool after = a->depth > b->depth || (a->depth == b->depth && a->sequence > b->sequence);
            if (!after) {
                break;
            }
            wx_order[j + 1] = wx_order[j];
            j--;
        }
        wx_order[j + 1] = current;
    }
    wx_raster_clear_rect(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, wx_dirty_rect.x, wx_dirty_rect.y, wx_dirty_rect.width, wx_dirty_rect.height);
    for (int i = 0; i < count; i++) {
        wx_element *element = &wx_elements[wx_order[i]];
        if (!element->visible) {
            continue;
        }
        uint32_t color = wx_effective_color(element);
        switch (element->type) {
            case WX_ELEMENT_RECTANGLE:
                if (element->border_radius[0] > 0 || element->border_radius[1] > 0 || element->border_radius[2] > 0 || element->border_radius[3] > 0) {
                    wx_raster_fill_rounded_rectangle(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, element->border_radius, color);
                } else {
                    wx_raster_fill_rectangle(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, color);
                }
                if (element->outline_thickness > 0) {
                    wx_raster_draw_outline(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, element->border_radius, element->outline_offset, element->outline_thickness, element->outline_angle, wx_effective_outline_color(element, element->outline_color_start), wx_effective_outline_color(element, element->outline_color_end));
                }
                break;
            case WX_ELEMENT_CIRCLE:
                wx_raster_fill_circle(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, color);
                break;
            case WX_ELEMENT_TRIANGLE:
                wx_raster_fill_triangle(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, color);
                break;
            case WX_ELEMENT_HEXAGON:
                wx_raster_fill_hexagon(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, color);
                break;
            case WX_ELEMENT_LINE:
                wx_raster_draw_line(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->x, element->y, element->width, element->height, element->thickness, color);
                break;
            case WX_ELEMENT_IMAGE:
                wx_raster_draw_image(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect, element->image_pixels, element->image_width, element->image_height, element->x, element->y, element->width, element->height, element->border_radius, element->opacity);
                break;
            case WX_ELEMENT_TEXT:
                wx_text_draw(element, wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &wx_dirty_rect);
                break;
        }
    }
    if (wx_config.flush != 0) {
        wx_config.flush(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, wx_screen_width_value, wx_dirty_rect.x, wx_dirty_rect.y, wx_dirty_rect.width, wx_dirty_rect.height);
    }
    wx_dirty = false;
    wx_dirty_rect.x = 0;
    wx_dirty_rect.y = 0;
    wx_dirty_rect.width = 0;
    wx_dirty_rect.height = 0;
    return WX_OK;
}
