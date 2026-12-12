/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_core.h"

#include "backend/wx_raster.h"
#include "backend/shadow/wx_shadow.h"
#include "../material/text/wx_text.h"
#include "../material/image/wx_image_decode.h"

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
#define WX_MAX_DIRTY_RECTS 16

static wx_draw_clip wx_dirty_rects[WX_MAX_DIRTY_RECTS];
static int wx_dirty_count = 0;

#define WX_NAME_HASH_SIZE 1024

static int wx_name_hash_table[WX_NAME_HASH_SIZE];
static int wx_abs_generation = 0;
static int wx_order_valid = 0;

#ifndef WX_PROFILE
#define WX_PROFILE 0
#endif

#if WX_PROFILE
static uint64_t wx_profile_values[4];

static uint64_t wx_profile_rdtsc(void)
{
    uint32_t lo = 0;
    uint32_t hi = 0;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}
#endif

uint64_t wx_profile_cycles(int stage)
{
#if WX_PROFILE
    if (stage < 0 || stage > 3) {
        return 0;
    }
    return wx_profile_values[stage];
#else
    (void)stage;
    return 0;
#endif
}

void wx_profile_reset(void)
{
#if WX_PROFILE
    for (int i = 0; i < 4; i++) {
        wx_profile_values[i] = 0;
    }
#endif
}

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
    int merged_any = 0;
    int i = 0;
    while (i < wx_dirty_count) {
        wx_draw_clip *rect = &wx_dirty_rects[i];
        int rect_x1 = rect->x + rect->width;
        int rect_y1 = rect->y + rect->height;
        int union_x0 = x0 < rect->x ? x0 : rect->x;
        int union_y0 = y0 < rect->y ? y0 : rect->y;
        int union_x1 = x1 > rect_x1 ? x1 : rect_x1;
        int union_y1 = y1 > rect_y1 ? y1 : rect_y1;
        int64_t union_area = (int64_t)(union_x1 - union_x0) * (int64_t)(union_y1 - union_y0);
        int64_t sum_area = (int64_t)(x1 - x0) * (int64_t)(y1 - y0) + (int64_t)rect->width * (int64_t)rect->height;
        if (x0 <= rect_x1 && x1 >= rect->x && y0 <= rect_y1 && y1 >= rect->y && union_area * 10 <= sum_area * 13) {
            x0 = union_x0;
            y0 = union_y0;
            x1 = union_x1;
            y1 = union_y1;
            merged_any = 1;
            wx_dirty_count--;
            if (i != wx_dirty_count) {
                *rect = wx_dirty_rects[wx_dirty_count];
            }
        } else {
            i++;
        }
    }
    if (merged_any != 0) {
        wx_dirty_rects[wx_dirty_count] = {x0, y0, x1 - x0, y1 - y0, false, x0, y0, x1 - x0, y1 - y0, {0, 0, 0, 0}};
        wx_dirty_count++;
        return;
    }
    if (wx_dirty_count < WX_MAX_DIRTY_RECTS) {
        wx_dirty_rects[wx_dirty_count] = {x0, y0, x1 - x0, y1 - y0, false, x0, y0, x1 - x0, y1 - y0, {0, 0, 0, 0}};
        wx_dirty_count++;
        return;
    }
    int union_x0 = x0;
    int union_y0 = y0;
    int union_x1 = x1;
    int union_y1 = y1;
    for (int i = 0; i < wx_dirty_count; i++) {
        if (wx_dirty_rects[i].x < union_x0) {
            union_x0 = wx_dirty_rects[i].x;
        }
        if (wx_dirty_rects[i].y < union_y0) {
            union_y0 = wx_dirty_rects[i].y;
        }
        if (wx_dirty_rects[i].x + wx_dirty_rects[i].width > union_x1) {
            union_x1 = wx_dirty_rects[i].x + wx_dirty_rects[i].width;
        }
        if (wx_dirty_rects[i].y + wx_dirty_rects[i].height > union_y1) {
            union_y1 = wx_dirty_rects[i].y + wx_dirty_rects[i].height;
        }
    }
    wx_dirty_rects[0] = {union_x0, union_y0, union_x1 - union_x0, union_y1 - union_y0, false, union_x0, union_y0, union_x1 - union_x0, union_y1 - union_y0, {0, 0, 0, 0}};
    wx_dirty_count = 1;
}

static void wx_mark_subtree_dirty(const wx_element *element)
{
    if (element->visible) {
        int grow = 0;
        if ((element->type == WX_ELEMENT_RECTANGLE || element->type == WX_ELEMENT_CONTAINER) && element->outline_thickness > 0) {
            int expand = element->outline_offset + element->outline_thickness;
            if (expand > 0) {
                grow = expand;
            }
        }
        if (element->has_shadow) {
            int shadow_grow_x = (element->shadow_offset_x < 0 ? -element->shadow_offset_x : element->shadow_offset_x) + (element->shadow_spread > 0 ? element->shadow_spread : 0) + element->shadow_blur;
            int shadow_grow_y = (element->shadow_offset_y < 0 ? -element->shadow_offset_y : element->shadow_offset_y) + (element->shadow_spread > 0 ? element->shadow_spread : 0) + element->shadow_blur;
            int shadow_grow = shadow_grow_x > shadow_grow_y ? shadow_grow_x : shadow_grow_y;
            if (shadow_grow > grow) {
                grow = shadow_grow;
            }
        }
        int abs_x = wx_core_absolute_x(element);
        int abs_y = wx_core_absolute_y(element);
        wx_mark_dirty(abs_x - grow, abs_y - grow, element->width + 2 * grow, element->height + 2 * grow);
    }
    int child = element->first_child_index;
    while (child >= 0) {
        int next = wx_elements[child].next_sibling_index;
        wx_mark_subtree_dirty(&wx_elements[child]);
        child = next;
    }
}

void wx_core_mark_element_dirty(const wx_element *element)
{
    if (element != 0) {
        wx_mark_subtree_dirty(element);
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
    element->parent_index = -1;
    element->has_gradient = 0;
    element->gradient_angle = 0.0;
    element->gradient_start = 0U;
    element->gradient_end = 0U;
    element->has_shadow = 0;
    element->shadow_offset_x = 0;
    element->shadow_offset_y = 0;
    element->shadow_blur = 0;
    element->shadow_spread = 0;
    element->shadow_color = 0U;
    element->glyph_cache = 0;
    element->glyph_cache_count = 0;
    element->glyph_cache_capacity = 0;
    element->surface_cache = 0;
    element->surface_width = 0;
    element->surface_height = 0;
    element->surface_origin_x = 0;
    element->surface_origin_y = 0;
    element->surface_valid = 0;
    element->surface_needs_update = 0;
    element->cache_stamp = 0;
    element->surface_bounds_valid = 0;
    element->abs_cache_x = 0;
    element->abs_cache_y = 0;
    element->abs_cache_generation = -1;
    element->abs_cache_generation_y = -1;
    element->first_child_index = -1;
    element->next_sibling_index = -1;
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
    for (int i = 0; i < WX_NAME_HASH_SIZE; i++) {
        wx_name_hash_table[i] = 0;
    }
    wx_config = *config;
    wx_backbuffer = backbuffer;
    wx_screen_width_value = config->width;
    wx_screen_height_value = config->height;
    wx_next_sequence = 1U;
    wx_dirty_count = 0;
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
    wx_dirty_count = 0;
    for (int i = 0; i < WX_NAME_HASH_SIZE; i++) {
        wx_name_hash_table[i] = 0;
    }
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

static uint32_t wx_name_hash(const char *name)
{
    uint32_t hash = 2166136261U;
    const unsigned char *bytes = (const unsigned char *)name;
    while (*bytes != 0) {
        hash ^= (uint32_t)*bytes;
        hash *= 16777619U;
        bytes++;
    }
    return hash;
}

static void wx_hash_insert(int index)
{
    uint32_t slot = wx_name_hash(wx_elements[index].name) & (uint32_t)(WX_NAME_HASH_SIZE - 1);
    while (wx_name_hash_table[slot] != 0) {
        slot = (slot + 1U) & (uint32_t)(WX_NAME_HASH_SIZE - 1);
    }
    wx_name_hash_table[slot] = index + 1;
}

static void wx_hash_remove(int index)
{
    uint32_t mask = (uint32_t)(WX_NAME_HASH_SIZE - 1);
    uint32_t slot = wx_name_hash(wx_elements[index].name) & mask;
    while (wx_name_hash_table[slot] != 0 && wx_name_hash_table[slot] != index + 1) {
        slot = (slot + 1U) & mask;
    }
    if (wx_name_hash_table[slot] == 0) {
        return;
    }
    wx_name_hash_table[slot] = 0;
    int cluster[WX_MAX_ELEMENTS];
    int cluster_count = 0;
    slot = (slot + 1U) & mask;
    while (wx_name_hash_table[slot] != 0 && cluster_count < WX_MAX_ELEMENTS) {
        cluster[cluster_count] = wx_name_hash_table[slot] - 1;
        cluster_count++;
        wx_name_hash_table[slot] = 0;
        slot = (slot + 1U) & mask;
    }
    for (int i = 0; i < cluster_count; i++) {
        wx_hash_insert(cluster[i]);
    }
}

wx_element *wx_core_find(const char *name)
{
    if (name == 0) {
        return 0;
    }
    uint32_t mask = (uint32_t)(WX_NAME_HASH_SIZE - 1);
    uint32_t slot = wx_name_hash(name) & mask;
    while (wx_name_hash_table[slot] != 0) {
        int index = wx_name_hash_table[slot] - 1;
        if (wx_elements[index].used && wx_name_equals(wx_elements[index].name, name)) {
            return &wx_elements[index];
        }
        slot = (slot + 1U) & mask;
    }
    return 0;
}

static void wx_detach_from_parent(wx_element *element)
{
    int parent_index = element->parent_index;
    int my_index = (int)(element - wx_elements);
    int next_sibling = element->next_sibling_index;
    element->next_sibling_index = -1;
    if (parent_index < 0 || parent_index >= WX_MAX_ELEMENTS || !wx_elements[parent_index].used) {
        return;
    }
    wx_element *parent = &wx_elements[parent_index];
    if (parent->first_child_index == my_index) {
        parent->first_child_index = next_sibling;
        return;
    }
    int cursor = parent->first_child_index;
    while (cursor >= 0 && wx_elements[cursor].next_sibling_index != my_index) {
        cursor = wx_elements[cursor].next_sibling_index;
    }
    if (cursor >= 0) {
        wx_elements[cursor].next_sibling_index = next_sibling;
    }
}

static void wx_attach_to_parent(wx_element *element, int parent_index)
{
    element->parent_index = parent_index;
    element->next_sibling_index = wx_elements[parent_index].first_child_index;
    wx_elements[parent_index].first_child_index = (int)(element - wx_elements);
}

static void wx_invalidate_cache_from(wx_element *start)
{
    wx_element *cursor = start;
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        cursor->surface_needs_update = 1;
        cursor->surface_bounds_valid = 0;
        int parent_index = cursor->parent_index;
        cursor = parent_index >= 0 && parent_index < WX_MAX_ELEMENTS && wx_elements[parent_index].used ? &wx_elements[parent_index] : 0;
        guard++;
    }
}

void wx_core_invalidate_cache_chain(wx_element *element, int include_self)
{
    if (element == 0) {
        return;
    }
    wx_element *start = element;
    if (!include_self) {
        int parent_index = element->parent_index;
        start = parent_index >= 0 && parent_index < WX_MAX_ELEMENTS && wx_elements[parent_index].used ? &wx_elements[parent_index] : 0;
    }
    wx_invalidate_cache_from(start);
}

void wx_core_bump_abs_generation(void)
{
    wx_abs_generation++;
}

void wx_core_invalidate_order(void)
{
    wx_order_valid = 0;
}

int wx_core_parent_index_of(const wx_element *element)
{
    if (element == 0) {
        return -1;
    }
    return element->parent_index;
}

const wx_element *wx_core_parent_of(const wx_element *element)
{
    if (element == 0 || element->parent_index < 0 || element->parent_index >= WX_MAX_ELEMENTS) {
        return 0;
    }
    const wx_element *parent = &wx_elements[element->parent_index];
    return parent->used ? parent : 0;
}

int wx_core_absolute_x(const wx_element *element)
{
    if (element == 0) {
        return 0;
    }
    if (element->abs_cache_generation == wx_abs_generation) {
        return element->abs_cache_x;
    }
    const wx_element *parent = wx_core_parent_of(element);
    int x = element->x + (parent != 0 ? wx_core_absolute_x(parent) : 0);
    wx_element *mutable_element = (wx_element *)element;
    mutable_element->abs_cache_x = x;
    mutable_element->abs_cache_generation = wx_abs_generation;
    return x;
}

int wx_core_absolute_y(const wx_element *element)
{
    if (element == 0) {
        return 0;
    }
    if (element->abs_cache_generation_y == wx_abs_generation) {
        return element->abs_cache_y;
    }
    const wx_element *parent = wx_core_parent_of(element);
    int y = element->y + (parent != 0 ? wx_core_absolute_y(parent) : 0);
    wx_element *mutable_element = (wx_element *)element;
    mutable_element->abs_cache_y = y;
    mutable_element->abs_cache_generation_y = wx_abs_generation;
    return y;
}

int wx_core_set_parent(wx_element *element, const char *parent_name)
{
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (parent_name == 0) {
        int old_parent_index = element->parent_index;
        if (old_parent_index >= 0 && old_parent_index < WX_MAX_ELEMENTS && wx_elements[old_parent_index].used) {
            wx_invalidate_cache_from(&wx_elements[old_parent_index]);
        }
        wx_detach_from_parent(element);
        element->parent_index = -1;
        wx_core_bump_abs_generation();
        return WX_OK;
    }
    wx_element *candidate = wx_core_find(parent_name);
    if (candidate == 0) {
        return WX_ERR_NOT_FOUND;
    }
    const wx_element *cursor = candidate;
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        if (cursor == element) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        cursor = wx_core_parent_of(cursor);
        guard++;
    }
    int old_parent_index = element->parent_index;
    if (old_parent_index >= 0 && old_parent_index < WX_MAX_ELEMENTS && wx_elements[old_parent_index].used) {
        wx_invalidate_cache_from(&wx_elements[old_parent_index]);
    }
    wx_detach_from_parent(element);
    wx_attach_to_parent(element, (int)(candidate - wx_elements));
    wx_invalidate_cache_from(candidate);
    wx_core_bump_abs_generation();
    return WX_OK;
}

static void wx_core_dispose_element(wx_element *element)
{
    wx_core_free(element->surface_cache);
    element->surface_cache = 0;
    element->surface_width = 0;
    element->surface_height = 0;
    element->surface_valid = 0;
    element->surface_needs_update = 0;
    element->surface_bounds_valid = 0;
    switch (element->type) {
        case WX_ELEMENT_IMAGE:
            wx_image_decode_free_pixels(element->image_pixels);
            element->image_pixels = 0;
            break;
        case WX_ELEMENT_TEXT:
            wx_text_dispose(element);
            break;
        default:
            break;
    }
}

static bool wx_core_is_descendant_of(const wx_element *element, int ancestor_index)
{
    const wx_element *parent = wx_core_parent_of(element);
    int guard = 0;
    while (parent != 0 && guard < WX_MAX_ELEMENTS) {
        if (parent == &wx_elements[ancestor_index]) {
            return true;
        }
        parent = wx_core_parent_of(parent);
        guard++;
    }
    return false;
}

static void wx_core_remove_index(int index)
{
    wx_element *element = &wx_elements[index];
    wx_hash_remove(index);
    wx_core_bump_abs_generation();
    wx_core_invalidate_order();
    int parent_index = element->parent_index;
    if (parent_index >= 0 && parent_index < WX_MAX_ELEMENTS && wx_elements[parent_index].used) {
        wx_invalidate_cache_from(&wx_elements[parent_index]);
    }
    wx_core_mark_element_dirty(element);
    wx_core_dispose_element(element);
    wx_detach_from_parent(element);
    wx_clear_element(element);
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
            element->parent_index = -1;
            element->has_gradient = 0;
            element->gradient_angle = 0.0;
            element->gradient_start = 0U;
            element->gradient_end = 0U;
            element->has_shadow = 0;
            element->shadow_offset_x = 0;
            element->shadow_offset_y = 0;
            element->shadow_blur = 0;
            element->shadow_spread = 0;
            element->shadow_color = 0U;
            element->glyph_cache = 0;
            element->glyph_cache_count = 0;
            element->glyph_cache_capacity = 0;
            element->surface_cache = 0;
            element->surface_width = 0;
            element->surface_height = 0;
            element->surface_origin_x = 0;
            element->surface_origin_y = 0;
            element->surface_valid = 0;
            element->surface_needs_update = 0;
            element->cache_stamp = 0;
            element->surface_bounds_valid = 0;
            element->abs_cache_x = 0;
            element->abs_cache_y = 0;
            element->abs_cache_generation = -1;
            element->abs_cache_generation_y = -1;
    element->abs_cache_generation_y = -1;
            element->first_child_index = -1;
            element->next_sibling_index = -1;
            wx_next_sequence++;
            wx_hash_insert(i);
            wx_core_bump_abs_generation();
            wx_core_invalidate_order();
            wx_core_mark_element_dirty(element);
            return WX_OK;
        }
    }
    return WX_ERR_FULL;
}

static void wx_core_remove_subtree(int index)
{
    while (wx_elements[index].first_child_index >= 0) {
        int child = wx_elements[index].first_child_index;
        wx_core_remove_subtree(child);
    }
    wx_core_remove_index(index);
}

int wx_core_remove(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    wx_core_remove_subtree((int)(element - wx_elements));
    return WX_OK;
}

static int wx_sorted_count = 0;
static uint32_t wx_render_counter = 0;

#define WX_GRID_CELL_SIZE 256
#define WX_GRID_MAX_COLS 16
#define WX_GRID_MAX_ROWS 9
#define WX_GRID_MAX_PER_CELL 64

static int wx_grid_cells[WX_GRID_MAX_ROWS][WX_GRID_MAX_COLS][WX_GRID_MAX_PER_CELL];
static uint8_t wx_grid_counts[WX_GRID_MAX_ROWS][WX_GRID_MAX_COLS];
static uint8_t wx_grid_overflow[WX_GRID_MAX_ROWS][WX_GRID_MAX_COLS];
static int wx_candidate_marks[WX_MAX_ELEMENTS];
static int wx_candidate_counter = 0;

static int wx_paint_grow_of(const wx_element *element)
{
    int grow = 0;
    if ((element->type == WX_ELEMENT_RECTANGLE || element->type == WX_ELEMENT_CONTAINER) && element->outline_thickness > 0) {
        int expand = element->outline_offset + element->outline_thickness;
        if (expand > grow) {
            grow = expand;
        }
    }
    if (element->has_shadow) {
        int grow_x = (element->shadow_offset_x < 0 ? -element->shadow_offset_x : element->shadow_offset_x) + (element->shadow_spread > 0 ? element->shadow_spread : 0) + element->shadow_blur;
        int grow_y = (element->shadow_offset_y < 0 ? -element->shadow_offset_y : element->shadow_offset_y) + (element->shadow_spread > 0 ? element->shadow_spread : 0) + element->shadow_blur;
        int shadow_grow = grow_x > grow_y ? grow_x : grow_y;
        if (shadow_grow > grow) {
            grow = shadow_grow;
        }
    }
    return grow;
}

static void wx_core_build_clip(const wx_element *element, const wx_draw_clip *base_clip, const wx_element *clip_stop, wx_draw_clip *out_clip, int origin_x, int origin_y)
{
    *out_clip = *base_clip;
    out_clip->rounded = false;
    if (element == clip_stop) {
        return;
    }
    const wx_element *ancestor = wx_core_parent_of(element);
    int guard = 0;
    while (ancestor != 0 && guard < WX_MAX_ELEMENTS) {
        if (ancestor->overflow == WX_OVERFLOW_HIDDEN) {
            int ancestor_x = wx_core_absolute_x(ancestor) - origin_x;
            int ancestor_y = wx_core_absolute_y(ancestor) - origin_y;
            int clipped_x0 = out_clip->x > ancestor_x ? out_clip->x : ancestor_x;
            int clipped_y0 = out_clip->y > ancestor_y ? out_clip->y : ancestor_y;
            int clip_x1 = out_clip->x + out_clip->width < ancestor_x + ancestor->width ? out_clip->x + out_clip->width : ancestor_x + ancestor->width;
            int clip_y1 = out_clip->y + out_clip->height < ancestor_y + ancestor->height ? out_clip->y + out_clip->height : ancestor_y + ancestor->height;
            out_clip->x = clipped_x0;
            out_clip->y = clipped_y0;
            out_clip->width = clip_x1 > clipped_x0 ? clip_x1 - clipped_x0 : 0;
            out_clip->height = clip_y1 > clipped_y0 ? clip_y1 - clipped_y0 : 0;
            bool has_radius = ancestor->border_radius[0] > 0 || ancestor->border_radius[1] > 0 || ancestor->border_radius[2] > 0 || ancestor->border_radius[3] > 0;
            if (!out_clip->rounded && has_radius) {
                out_clip->rounded = true;
                out_clip->rounded_x = ancestor_x;
                out_clip->rounded_y = ancestor_y;
                out_clip->rounded_width = ancestor->width;
                out_clip->rounded_height = ancestor->height;
                for (int r = 0; r < 4; r++) {
                    out_clip->rounded_radii[r] = ancestor->border_radius[r];
                }
            }
        }
        if (ancestor == clip_stop) {
            break;
        }
        ancestor = wx_core_parent_of(ancestor);
        guard++;
    }
}

static void wx_core_draw_element(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_draw_clip *base_clip, const wx_element *clip_stop, int origin_x, int origin_y)
{
    int abs_x = wx_core_absolute_x(element) - origin_x;
    int abs_y = wx_core_absolute_y(element) - origin_y;
    wx_draw_clip clip;
    wx_core_build_clip(element, base_clip, clip_stop, &clip, origin_x, origin_y);
    wx_gradient gradient;
    gradient.enabled = element->has_gradient != 0;
    gradient.angle = element->gradient_angle;
    gradient.start = wx_effective_outline_color(element, element->gradient_start);
    gradient.end = wx_effective_outline_color(element, element->gradient_end);
    const wx_gradient *gradient_ptr = gradient.enabled ? &gradient : 0;
    uint32_t color = wx_effective_color(element);
    switch (element->type) {
        case WX_ELEMENT_RECTANGLE:
        case WX_ELEMENT_CONTAINER:
            if (element->has_shadow) {
                wx_shadow_draw(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->border_radius, element->shadow_offset_x, element->shadow_offset_y, element->shadow_blur, element->shadow_spread, wx_effective_outline_color(element, element->shadow_color));
            }
            if (element->border_radius[0] > 0 || element->border_radius[1] > 0 || element->border_radius[2] > 0 || element->border_radius[3] > 0) {
                wx_raster_fill_rounded_rectangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->border_radius, color, gradient_ptr);
            } else {
                wx_raster_fill_rectangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient_ptr);
            }
            if (element->outline_thickness > 0) {
                wx_raster_draw_outline(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->border_radius, element->outline_offset, element->outline_thickness, element->outline_angle, wx_effective_outline_color(element, element->outline_color_start), wx_effective_outline_color(element, element->outline_color_end));
            }
            break;
        case WX_ELEMENT_CIRCLE:
            wx_raster_fill_circle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient_ptr);
            break;
        case WX_ELEMENT_TRIANGLE:
            wx_raster_fill_triangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient_ptr);
            break;
        case WX_ELEMENT_HEXAGON:
            wx_raster_fill_hexagon(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient_ptr);
            break;
        case WX_ELEMENT_LINE:
            wx_raster_draw_line(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->thickness, color, gradient_ptr);
            break;
        case WX_ELEMENT_IMAGE:
            wx_raster_draw_image(framebuffer, framebuffer_width, framebuffer_height, &clip, element->image_pixels, element->image_width, element->image_height, abs_x, abs_y, element->width, element->height, element->border_radius, element->opacity);
            break;
        case WX_ELEMENT_TEXT:
            wx_text_draw(element, framebuffer, framebuffer_width, framebuffer_height, &clip, origin_x, origin_y);
            break;
    }
}

static bool wx_core_has_children(const wx_element *element)
{
    int child = element->first_child_index;
    return child >= 0 && child < WX_MAX_ELEMENTS && wx_elements[child].used;
}

static void wx_core_stamp_subtree(wx_element *element, int stamp)
{
    element->cache_stamp = stamp;
    int child = element->first_child_index;
    while (child >= 0) {
        int next = wx_elements[child].next_sibling_index;
        wx_core_stamp_subtree(&wx_elements[child], stamp);
        child = next;
    }
}

static void wx_core_extent_walk(wx_element *element, int root_abs_x, int root_abs_y, int *min_x, int *min_y, int *max_x, int *max_y)
{
    int rel_x = wx_core_absolute_x(element) - root_abs_x;
    int rel_y = wx_core_absolute_y(element) - root_abs_y;
    int grow = wx_paint_grow_of(element);
    if (rel_x - grow < *min_x) {
        *min_x = rel_x - grow;
    }
    if (rel_y - grow < *min_y) {
        *min_y = rel_y - grow;
    }
    if (rel_x + element->width + grow > *max_x) {
        *max_x = rel_x + element->width + grow;
    }
    if (rel_y + element->height + grow > *max_y) {
        *max_y = rel_y + element->height + grow;
    }
    int child = element->first_child_index;
    while (child >= 0) {
        int next = wx_elements[child].next_sibling_index;
        wx_core_extent_walk(&wx_elements[child], root_abs_x, root_abs_y, min_x, min_y, max_x, max_y);
        child = next;
    }
}

static bool wx_core_render_subtree_to_cache(wx_element *root, const wx_draw_clip *dirty_global)
{
    int root_index = (int)(root - wx_elements);
    int root_abs_x = wx_core_absolute_x(root);
    int root_abs_y = wx_core_absolute_y(root);
    int min_x = root->surface_origin_x;
    int min_y = root->surface_origin_y;
    int cache_width = root->surface_width;
    int cache_height = root->surface_height;
    if (!root->surface_bounds_valid) {
        min_x = 0;
        min_y = 0;
        int max_x = root->width;
        int max_y = root->height;
        wx_core_extent_walk(root, root_abs_x, root_abs_y, &min_x, &min_y, &max_x, &max_y);
        cache_width = max_x - min_x;
        cache_height = max_y - min_y;
    }
    if (cache_width <= 0 || cache_height <= 0 || cache_width > 2048 || cache_height > 2048) {
        return false;
    }
    int origin_global_x = root_abs_x + min_x;
    int origin_global_y = root_abs_y + min_y;
    int full = root->surface_cache == 0 || root->surface_width != cache_width || root->surface_height != cache_height || root->surface_origin_x != min_x || root->surface_origin_y != min_y;
    wx_draw_clip base_clip;
    if (full) {
        wx_core_free(root->surface_cache);
        root->surface_cache = (uint32_t *)wx_core_alloc((size_t)cache_width * (size_t)cache_height * sizeof(uint32_t));
        root->surface_width = cache_width;
        root->surface_height = cache_height;
        root->surface_origin_x = min_x;
        root->surface_origin_y = min_y;
        if (root->surface_cache == 0) {
            root->surface_valid = 0;
            root->surface_needs_update = 0;
            return false;
        }
        for (int i = 0; i < cache_width * cache_height; i++) {
            root->surface_cache[i] = 0U;
        }
        base_clip = {0, 0, cache_width, cache_height, false, 0, 0, cache_width, cache_height, {0, 0, 0, 0}};
    } else if (dirty_global == 0) {
        for (int i = 0; i < cache_width * cache_height; i++) {
            root->surface_cache[i] = 0U;
        }
        base_clip = {0, 0, cache_width, cache_height, false, 0, 0, cache_width, cache_height, {0, 0, 0, 0}};
    } else {
        int local_x0 = dirty_global->x - origin_global_x;
        int local_y0 = dirty_global->y - origin_global_y;
        int local_x1 = local_x0 + dirty_global->width;
        int local_y1 = local_y0 + dirty_global->height;
        if (local_x0 < 0) {
            local_x0 = 0;
        }
        if (local_y0 < 0) {
            local_y0 = 0;
        }
        if (local_x1 > cache_width) {
            local_x1 = cache_width;
        }
        if (local_y1 > cache_height) {
            local_y1 = cache_height;
        }
        if (local_x1 <= local_x0 || local_y1 <= local_y0) {
            return true;
        }
        for (int y = local_y0; y < local_y1; y++) {
            for (int x = local_x0; x < local_x1; x++) {
                root->surface_cache[y * cache_width + x] = 0U;
            }
        }
        base_clip = {local_x0, local_y0, local_x1 - local_x0, local_y1 - local_y0, false, local_x0, local_y0, local_x1 - local_x0, local_y1 - local_y0, {0, 0, 0, 0}};
    }
    for (int i = 0; i < wx_sorted_count; i++) {
        wx_element *element = &wx_elements[wx_order[i]];
        if (!element->visible) {
            continue;
        }
        if (element != root && !wx_core_is_descendant_of(element, root_index)) {
            continue;
        }
        wx_core_draw_element(element, root->surface_cache, cache_width, cache_height, &base_clip, root, origin_global_x, origin_global_y);
    }
    root->surface_valid = 1;
    root->surface_bounds_valid = 1;
    if (full) {
        root->surface_needs_update = 0;
    }
    return true;
}

static void wx_core_blit_surface(wx_element *root, uint32_t *__restrict__ framebuffer, int framebuffer_width, const wx_draw_clip *clip)
{
    int origin_x = wx_core_absolute_x(root) + root->surface_origin_x;
    int origin_y = wx_core_absolute_y(root) + root->surface_origin_y;
    int x0 = origin_x > clip->x ? origin_x : clip->x;
    int y0 = origin_y > clip->y ? origin_y : clip->y;
    int x1 = origin_x + root->surface_width < clip->x + clip->width ? origin_x + root->surface_width : clip->x + clip->width;
    int y1 = origin_y + root->surface_height < clip->y + clip->height ? origin_y + root->surface_height : clip->y + clip->height;
    bool rounded_clip = clip->rounded;
    for (int gy = y0; gy < y1; gy++) {
        uint32_t *dst_row = framebuffer + gy * framebuffer_width;
        const uint32_t *src_row = root->surface_cache + (gy - origin_y) * root->surface_width;
        int gx = x0;
        while (gx < x1) {
            uint32_t pixel = src_row[gx - origin_x];
            uint32_t alpha = (pixel >> 24) & 0xFFU;
            if (alpha == 255U && (!rounded_clip || wx_raster_point_in_clip(clip, gx, gy))) {
                int run_start = gx;
                while (gx < x1) {
                    uint32_t run_pixel = src_row[gx - origin_x];
                    if (((run_pixel >> 24) & 0xFFU) != 255U) {
                        break;
                    }
                    if (rounded_clip && !wx_raster_point_in_clip(clip, gx, gy)) {
                        break;
                    }
                    gx++;
                }
                const uint32_t *src_ptr = &src_row[run_start - origin_x];
                uint32_t *dst_ptr = &dst_row[run_start];
                int run_count = gx - run_start;
                __asm__ volatile("cld; rep movsl" : "+S"(src_ptr), "+D"(dst_ptr), "+c"(run_count) :: "memory");
            } else {
                if (alpha != 0U && (!rounded_clip || wx_raster_point_in_clip(clip, gx, gy))) {
                    uint32_t color = (((pixel >> 16) & 0xFFU) << 24) | (((pixel >> 8) & 0xFFU) << 16) | ((pixel & 0xFFU) << 8) | alpha;
                    wx_raster_blend_pixel(framebuffer, framebuffer_width, gx, gy, color);
                }
                gx++;
            }
        }
    }
}

int wx_core_render(void)
{
    if (!wx_initialized || wx_backbuffer == 0) {
        return WX_ERR_NOT_INITIALIZED;
    }
    if (wx_dirty_count == 0) {
        return WX_OK;
    }
    int count = wx_sorted_count;
    if (!wx_order_valid) {
        count = 0;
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
    wx_sorted_count = count;
        wx_order_valid = 1;
    }
    int grid_cols = (wx_screen_width_value + WX_GRID_CELL_SIZE - 1) / WX_GRID_CELL_SIZE;
    int grid_rows = (wx_screen_height_value + WX_GRID_CELL_SIZE - 1) / WX_GRID_CELL_SIZE;
    if (grid_cols > WX_GRID_MAX_COLS) {
        grid_cols = WX_GRID_MAX_COLS;
    }
    if (grid_rows > WX_GRID_MAX_ROWS) {
        grid_rows = WX_GRID_MAX_ROWS;
    }
    bool grid_overflow_all = wx_screen_width_value > WX_GRID_MAX_COLS * WX_GRID_CELL_SIZE || wx_screen_height_value > WX_GRID_MAX_ROWS * WX_GRID_CELL_SIZE;
    for (int gy = 0; gy < grid_rows; gy++) {
        for (int gx = 0; gx < grid_cols; gx++) {
            wx_grid_counts[gy][gx] = 0;
            wx_grid_overflow[gy][gx] = 0;
        }
    }
    for (int oi = 0; oi < count; oi++) {
        wx_element *element = &wx_elements[wx_order[oi]];
        if (!element->used) {
            continue;
        }
        int grow = wx_paint_grow_of(element);
        int bx0 = wx_core_absolute_x(element) - grow;
        int by0 = wx_core_absolute_y(element) - grow;
        int bx1 = bx0 + element->width + 2 * grow;
        int by1 = by0 + element->height + 2 * grow;
        if (bx1 <= 0 || by1 <= 0 || bx0 >= grid_cols * WX_GRID_CELL_SIZE || by0 >= grid_rows * WX_GRID_CELL_SIZE) {
            continue;
        }
        int cx0 = bx0 / WX_GRID_CELL_SIZE;
        int cx1 = (bx1 - 1) / WX_GRID_CELL_SIZE;
        int cy0 = by0 / WX_GRID_CELL_SIZE;
        int cy1 = (by1 - 1) / WX_GRID_CELL_SIZE;
        if (cx0 < 0) {
            cx0 = 0;
        }
        if (cy0 < 0) {
            cy0 = 0;
        }
        if (cx1 >= grid_cols) {
            cx1 = grid_cols - 1;
        }
        if (cy1 >= grid_rows) {
            cy1 = grid_rows - 1;
        }
        for (int gy = cy0; gy <= cy1; gy++) {
            for (int gx = cx0; gx <= cx1; gx++) {
                if (wx_grid_counts[gy][gx] < WX_GRID_MAX_PER_CELL) {
                    wx_grid_cells[gy][gx][wx_grid_counts[gy][gx]] = wx_order[oi];
                    wx_grid_counts[gy][gx]++;
                } else {
                    wx_grid_overflow[gy][gx] = 1;
                }
            }
        }
    }
    int updated_roots[WX_MAX_ELEMENTS];
    int updated_count = 0;
    int rect_count = wx_dirty_count;
    for (int r = 0; r < rect_count; r++) {
        wx_draw_clip dirty = wx_dirty_rects[r];
#if WX_PROFILE
        uint64_t profile_begin = wx_profile_rdtsc();
#endif
        wx_raster_clear_rect(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, dirty.x, dirty.y, dirty.width, dirty.height);
#if WX_PROFILE
        wx_profile_values[WX_PROFILE_CLEAR] += wx_profile_rdtsc() - profile_begin;
        uint64_t profile_loop_begin = wx_profile_rdtsc();
        uint64_t profile_blit_begin = 0;
        uint64_t profile_blit_elapsed = 0;
#endif
        wx_render_counter++;
        if (wx_render_counter == 0U) {
            wx_render_counter++;
        }
        int stamp = (int)wx_render_counter;
        wx_candidate_counter++;
        if (wx_candidate_counter == 0) {
            for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
                wx_candidate_marks[i] = 0;
            }
            wx_candidate_counter = 1;
        }
        int cand_stamp = wx_candidate_counter;
        if (grid_overflow_all) {
            for (int i = 0; i < count; i++) {
                wx_candidate_marks[wx_order[i]] = cand_stamp;
            }
        } else {
            int ccx0 = dirty.x / WX_GRID_CELL_SIZE;
            int ccx1 = (dirty.x + dirty.width - 1) / WX_GRID_CELL_SIZE;
            int ccy0 = dirty.y / WX_GRID_CELL_SIZE;
            int ccy1 = (dirty.y + dirty.height - 1) / WX_GRID_CELL_SIZE;
            if (ccx0 < 0) {
                ccx0 = 0;
            }
            if (ccy0 < 0) {
                ccy0 = 0;
            }
            if (ccx1 >= grid_cols) {
                ccx1 = grid_cols - 1;
            }
            if (ccy1 >= grid_rows) {
                ccy1 = grid_rows - 1;
            }
            for (int gy = ccy0; gy <= ccy1; gy++) {
                for (int gx = ccx0; gx <= ccx1; gx++) {
                    if (wx_grid_overflow[gy][gx]) {
                        for (int i = 0; i < count; i++) {
                            wx_candidate_marks[wx_order[i]] = cand_stamp;
                        }
                    } else {
                        for (int slot = 0; slot < wx_grid_counts[gy][gx]; slot++) {
                            wx_candidate_marks[wx_grid_cells[gy][gx][slot]] = cand_stamp;
                        }
                    }
                }
            }
        }
        for (int i = 0; i < count; i++) {
            wx_element *element = &wx_elements[wx_order[i]];
            if (element->cache_stamp == stamp) {
                continue;
            }
            if (wx_candidate_marks[wx_order[i]] != cand_stamp) {
                continue;
            }
            if (!element->visible) {
                continue;
            }
            int abs_x = wx_core_absolute_x(element);
            int abs_y = wx_core_absolute_y(element);
            int paint_grow = wx_paint_grow_of(element);
            if (abs_x + element->width + paint_grow <= dirty.x || abs_y + element->height + paint_grow <= dirty.y || abs_x - paint_grow >= dirty.x + dirty.width || abs_y - paint_grow >= dirty.y + dirty.height) {
                continue;
            }
            if (wx_core_has_children(element) || element->has_gradient || element->has_shadow) {
                int cache_needs_update = element->surface_needs_update;
                if (!element->surface_valid || cache_needs_update) {
                    wx_core_render_subtree_to_cache(element, &dirty);
                    if (element->surface_valid && cache_needs_update) {
                        int root_index = (int)(element - wx_elements);
                        bool already_tracked = false;
                        for (int u = 0; u < updated_count; u++) {
                            if (updated_roots[u] == root_index) {
                                already_tracked = true;
                                break;
                            }
                        }
                        if (!already_tracked) {
                            updated_roots[updated_count] = root_index;
                            updated_count++;
                        }
                    }
                }
                if (element->surface_valid && element->surface_cache != 0) {
                    wx_draw_clip clip;
                    wx_core_build_clip(element, &dirty, 0, &clip, 0, 0);
#if WX_PROFILE
                    profile_blit_begin = wx_profile_rdtsc();
#endif
                    wx_core_blit_surface(element, wx_backbuffer, wx_screen_width_value, &clip);
#if WX_PROFILE
                    profile_blit_elapsed += wx_profile_rdtsc() - profile_blit_begin;
#endif
                    wx_core_stamp_subtree(element, stamp);
                    continue;
                }
            }
            wx_core_draw_element(element, wx_backbuffer, wx_screen_width_value, wx_screen_height_value, &dirty, 0, 0, 0);
        }
#if WX_PROFILE
        wx_profile_values[WX_PROFILE_DRAW] += (wx_profile_rdtsc() - profile_loop_begin) - profile_blit_elapsed;
        wx_profile_values[WX_PROFILE_BLIT] += profile_blit_elapsed;
        profile_begin = wx_profile_rdtsc();
#endif
        if (wx_config.flush != 0) {
            wx_config.flush(wx_backbuffer, wx_screen_width_value, wx_screen_height_value, wx_screen_width_value, dirty.x, dirty.y, dirty.width, dirty.height);
        }
#if WX_PROFILE
        wx_profile_values[WX_PROFILE_FLUSH] += wx_profile_rdtsc() - profile_begin;
#endif
    }
    for (int u = 0; u < updated_count; u++) {
        wx_elements[updated_roots[u]].surface_needs_update = 0;
    }
    wx_dirty_count = 0;
    return WX_OK;
}
