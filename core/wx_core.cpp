/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wx_core.h"

#include "backend/wx_raster.h"
#include "../material/text/wx_text.h"
#include "backend/shadow/wx_shadow.h"

#define WX_MAX_DIRTY_RECTS 16

static void wx_core_dispose_owned(wx_element *element);

static wx_element wx_elements[WX_MAX_ELEMENTS];
static uint32_t wx_next_sequence = 1U;
static wx_init_config_t wx_config;
static int wx_initialized = 0;
static uint32_t *wx_backbuffer = 0;
static int wx_screen_width = 0;
static int wx_screen_height = 0;
static int wx_dirty_count = 0;
static uint64_t wx_profile_values[4];

struct wx_dirty_rect {
    int x;
    int y;
    int width;
    int height;
};

static wx_dirty_rect wx_rects[WX_MAX_DIRTY_RECTS];

static int wx_name_length(const char *name)
{
    int length = 0;
    while (name[length] != '\0') {
        length++;
    }
    return length;
}

static int wx_name_equals(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static uint64_t wx_profile_rdtsc(void)
{
#if defined(__i386__) || defined(__x86_64__)
    uint32_t low = 0;
    uint32_t high = 0;
    __asm__ volatile("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | (uint64_t)low;
#else
    return 0;
#endif
}

uint64_t wx_profile_cycles(int stage)
{
    if (stage < 0 || stage > 3) {
        return 0;
    }
    return wx_profile_values[stage];
}

void wx_profile_reset(void)
{
    for (int i = 0; i < 4; i++) {
        wx_profile_values[i] = 0;
    }
}

struct wx_alloc_entry {
    void *ptr;
    size_t size;
};

static wx_alloc_entry wx_alloc_registry[1024];
static int wx_alloc_registry_count = 0;

void *wx_core_alloc(size_t size)
{
    if (wx_config.alloc == 0) {
        return 0;
    }
    void *ptr = wx_config.alloc(size);
    if (ptr != 0 && wx_alloc_registry_count < 1024) {
        wx_alloc_registry[wx_alloc_registry_count].ptr = ptr;
        wx_alloc_registry[wx_alloc_registry_count].size = size;
        wx_alloc_registry_count++;
    }
    return ptr;
}

static int wx_alloc_find_slot(void *ptr)
{
    for (int i = 0; i < wx_alloc_registry_count; i++) {
        if (wx_alloc_registry[i].ptr == ptr) {
            return i;
        }
    }
    return -1;
}

void wx_core_free(void *ptr)
{
    if (ptr == 0 || wx_config.free_fn == 0) {
        return;
    }
    int slot = wx_alloc_find_slot(ptr);
    if (slot >= 0) {
        wx_alloc_registry_count--;
        wx_alloc_registry[slot] = wx_alloc_registry[wx_alloc_registry_count];
    }
    wx_config.free_fn(ptr);
}

void *wx_core_realloc(void *ptr, size_t size)
{
    if (ptr == 0) {
        return wx_core_alloc(size);
    }
    if (size == 0) {
        wx_core_free(ptr);
        return 0;
    }
    int slot = wx_alloc_find_slot(ptr);
    size_t old_size = slot >= 0 ? wx_alloc_registry[slot].size : 0;
    void *next = wx_core_alloc(size);
    if (next == 0) {
        return 0;
    }
    size_t copy_size = old_size < size ? old_size : size;
    unsigned char *dst = (unsigned char *)next;
    unsigned char *src = (unsigned char *)ptr;
    for (size_t i = 0; i < copy_size; i++) {
        dst[i] = src[i];
    }
    wx_core_free(ptr);
    return next;
}

const wx_init_config_t *wx_core_config(void)
{
    return &wx_config;
}

char *wx_core_copy_string(const char *text)
{
    if (text == 0) {
        return 0;
    }
    int length = wx_name_length(text);
    char *copy = (char *)wx_core_alloc((size_t)length + 1U);
    if (copy == 0) {
        return 0;
    }
    for (int i = 0; i <= length; i++) {
        copy[i] = text[i];
    }
    return copy;
}

static void wx_clear_element(wx_element *element)
{
    for (int i = 0; i < WX_MAX_NAME_LENGTH; i++) {
        element->name[i] = '\0';
    }
    element->visible = 0;
    element->used = 0;
    element->type = WX_EL_RECTANGLE;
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
    element->outline_offset = 0;
    element->outline_angle = 0.0;
    element->outline_start = 0U;
    element->outline_end = 0U;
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
    element->blur_radius = 0;
    element->backdrop_blur = 0;
    element->parent_index = -1;
    element->first_child_index = -1;
    element->next_sibling_index = -1;
    element->image_pixels = 0;
    element->image_width = 0;
    element->image_height = 0;
    element->image_path = 0;
    element->text = 0;
    element->font_path = 0;
    element->font = 0;
    element->font_data = 0;
    element->glyph_cache = 0;
    element->glyph_cache_count = 0;
    element->glyph_cache_capacity = 0;
    element->font_size = 0;
    element->draggable = 0;
    element->resizable = 0;
    element->drag_hitbox_offset_x = 0;
    element->drag_hitbox_offset_y = 0;
    element->drag_hitbox_width = 0;
    element->drag_hitbox_height = 0;
    element->drag_hitbox_custom = 0;
    element->resize_hitbox_edge = 8;
    element->resize_corner_hitbox = 14;
    element->min_width = 0;
    element->min_height = 0;
    element->max_width = 0;
    element->max_height = 0;
    element->surface_cache = 0;
    element->surface_width = 0;
    element->surface_height = 0;
    element->surface_origin_x = 0;
    element->surface_origin_y = 0;
    element->surface_valid = 0;
    element->surface_needs_update = 0;
    element->cache_stamp = 0;
    element->shadow_slice = 0;
    element->shadow_slice_width = 0;
    element->shadow_slice_height = 0;
    element->shadow_key_blur = 0;
    element->shadow_key_color = 0U;
    element->shadow_key_radius[0] = 0;
    element->shadow_key_radius[1] = 0;
    element->shadow_key_radius[2] = 0;
    element->shadow_key_radius[3] = 0;
    element->shadow_last_gen_ms = 0U;
    element->shadow_generated = 0;
    element->hovered_prev = 0;
    element->hovered_entered = 0;
    element->hovered_left = 0;
}

int wx_core_init(const wx_init_config_t *config)
{
    if (config == 0 || config->width <= 0 || config->height <= 0 || config->alloc == 0 || config->free_fn == 0 || config->flush == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    if (wx_initialized) {
        wx_core_shutdown();
    }
    wx_config = *config;
    wx_screen_width = config->width;
    wx_screen_height = config->height;
    wx_backbuffer = (uint32_t *)wx_core_alloc((size_t)wx_screen_width * (size_t)wx_screen_height * sizeof(uint32_t));
    if (wx_backbuffer == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    for (int i = 0; i < wx_screen_width * wx_screen_height; i++) {
        wx_backbuffer[i] = 0U;
    }
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        wx_clear_element(&wx_elements[i]);
    }
    wx_next_sequence = 1U;
    wx_dirty_count = 0;
    wx_profile_reset();
    wx_initialized = 1;
    return WX_OK;
}

void wx_core_shutdown(void)
{
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        wx_element *element = &wx_elements[i];
        if (element->used) {
            wx_core_dispose_owned(element);
            wx_clear_element(element);
        }
    }
    wx_core_free(wx_backbuffer);
    wx_backbuffer = 0;
    wx_dirty_count = 0;
    wx_initialized = 0;
    wx_screen_width = 0;
    wx_screen_height = 0;
}

int wx_core_is_initialized(void)
{
    return wx_initialized;
}

int wx_core_screen_width(void)
{
    return wx_screen_width;
}

int wx_core_element_count(void)
{
    return WX_MAX_ELEMENTS;
}

wx_element *wx_core_element_at(int index)
{
    if (index < 0 || index >= WX_MAX_ELEMENTS || !wx_elements[index].used) {
        return 0;
    }
    return &wx_elements[index];
}

static const wx_element *wx_parent_of(const wx_element *element);

const wx_element *wx_core_parent(const wx_element *element)
{
    return wx_parent_of(element);
}

int wx_core_index_of(const wx_element *element)
{
    if (element == 0) {
        return -1;
    }
    return (int)(element - wx_elements);
}

int wx_core_screen_height(void)
{
    return wx_screen_height;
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

void wx_core_mark_rect(int x, int y, int width, int height)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + width;
    int y1 = y + height;
    if (x1 > wx_screen_width) {
        x1 = wx_screen_width;
    }
    if (y1 > wx_screen_height) {
        y1 = wx_screen_height;
    }
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    int merged_any = 0;
    int i = 0;
    while (i < wx_dirty_count) {
        wx_dirty_rect *rect = &wx_rects[i];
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
                wx_rects[i] = wx_rects[wx_dirty_count];
            }
        } else {
            i++;
        }
    }
    if (merged_any != 0) {
        wx_rects[wx_dirty_count].x = x0;
        wx_rects[wx_dirty_count].y = y0;
        wx_rects[wx_dirty_count].width = x1 - x0;
        wx_rects[wx_dirty_count].height = y1 - y0;
        wx_dirty_count++;
        return;
    }
    if (wx_dirty_count < WX_MAX_DIRTY_RECTS) {
        wx_rects[wx_dirty_count].x = x0;
        wx_rects[wx_dirty_count].y = y0;
        wx_rects[wx_dirty_count].width = x1 - x0;
        wx_rects[wx_dirty_count].height = y1 - y0;
        wx_dirty_count++;
        return;
    }
    int union_x0 = x0;
    int union_y0 = y0;
    int union_x1 = x1;
    int union_y1 = y1;
    for (int j = 0; j < wx_dirty_count; j++) {
        if (wx_rects[j].x < union_x0) {
            union_x0 = wx_rects[j].x;
        }
        if (wx_rects[j].y < union_y0) {
            union_y0 = wx_rects[j].y;
        }
        if (wx_rects[j].x + wx_rects[j].width > union_x1) {
            union_x1 = wx_rects[j].x + wx_rects[j].width;
        }
        if (wx_rects[j].y + wx_rects[j].height > union_y1) {
            union_y1 = wx_rects[j].y + wx_rects[j].height;
        }
    }
    wx_rects[0].x = union_x0;
    wx_rects[0].y = union_y0;
    wx_rects[0].width = union_x1 - union_x0;
    wx_rects[0].height = union_y1 - union_y0;
    wx_dirty_count = 1;
}

static const wx_element *wx_parent_of(const wx_element *element)
{
    if (element == 0 || element->parent_index < 0 || element->parent_index >= WX_MAX_ELEMENTS) {
        return 0;
    }
    const wx_element *parent = &wx_elements[element->parent_index];
    return parent->used ? parent : 0;
}

int wx_core_absolute_x(const wx_element *element)
{
    int result = 0;
    const wx_element *cursor = element;
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        result += cursor->x;
        cursor = wx_parent_of(cursor);
        guard++;
    }
    return result;
}

int wx_core_absolute_y(const wx_element *element)
{
    int result = 0;
    const wx_element *cursor = element;
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        result += cursor->y;
        cursor = wx_parent_of(cursor);
        guard++;
    }
    return result;
}

static void wx_core_detach(wx_element *element)
{
    int parent_index = element->parent_index;
    if (parent_index >= 0 && parent_index < WX_MAX_ELEMENTS && wx_elements[parent_index].used) {
        wx_element *parent = &wx_elements[parent_index];
        if (parent->first_child_index == (int)(element - wx_elements)) {
            parent->first_child_index = element->next_sibling_index;
        } else {
            int sibling = parent->first_child_index;
            int guard = 0;
            while (sibling >= 0 && guard < WX_MAX_ELEMENTS) {
                wx_element *current = &wx_elements[sibling];
                if (current->next_sibling_index == (int)(element - wx_elements)) {
                    current->next_sibling_index = element->next_sibling_index;
                    break;
                }
                sibling = current->next_sibling_index;
                guard++;
            }
        }
    }
    element->parent_index = -1;
    element->next_sibling_index = -1;
}

int wx_core_set_parent(wx_element *element, const char *parent_name)
{
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (parent_name == 0) {
        wx_core_mark_element_dirty(element);
        wx_core_invalidate_cache_chain(element);
        wx_core_detach(element);
        wx_core_mark_element_dirty(element);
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
        cursor = wx_parent_of(cursor);
        guard++;
    }
    wx_core_mark_element_dirty(element);
    wx_core_invalidate_cache_chain(element);
    wx_core_detach(element);
    wx_core_invalidate_cache_chain(candidate);
    element->parent_index = (int)(candidate - wx_elements);
    element->next_sibling_index = candidate->first_child_index;
    candidate->first_child_index = (int)(element - wx_elements);
    wx_core_mark_element_dirty(element);
    return WX_OK;
}

static int wx_paint_grow(const wx_element *element)
{
    int grow = 0;
    if ((element->type == WX_EL_RECTANGLE || element->type == WX_EL_CONTAINER) && element->outline_thickness > 0) {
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

void wx_core_invalidate_cache_chain(wx_element *element)
{
    const wx_element *cursor = element;
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        ((wx_element *)cursor)->surface_needs_update = 1;
        cursor = wx_parent_of(cursor);
        guard++;
    }
}

static int wx_core_has_children(const wx_element *element)
{
    int child = element->first_child_index;
    return child >= 0 && child < WX_MAX_ELEMENTS && wx_elements[child].used;
}

static int wx_core_is_cache_root(const wx_element *element)
{
    return wx_core_has_children(element) || element->has_shadow || element->has_gradient || element->outline_thickness > 0;
}

static int wx_core_is_descendant(const wx_element *element, const wx_element *ancestor)
{
    const wx_element *cursor = wx_parent_of(element);
    int guard = 0;
    while (cursor != 0 && guard < WX_MAX_ELEMENTS) {
        if (cursor == ancestor) {
            return 1;
        }
        cursor = wx_parent_of(cursor);
        guard++;
    }
    return 0;
}

static void wx_core_stamp_subtree(wx_element *element, int stamp)
{
    element->cache_stamp = stamp;
    int child = element->first_child_index;
    int guard = 0;
    while (child >= 0 && child < WX_MAX_ELEMENTS && guard < WX_MAX_ELEMENTS) {
        wx_core_stamp_subtree(&wx_elements[child], stamp);
        child = wx_elements[child].next_sibling_index;
        guard++;
    }
}

static void wx_core_extent_walk(wx_element *element, int root_abs_x, int root_abs_y, int *min_x, int *min_y, int *max_x, int *max_y)
{
    int rel_x = wx_core_absolute_x(element) - root_abs_x;
    int rel_y = wx_core_absolute_y(element) - root_abs_y;
    int grow = wx_paint_grow(element);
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
    int guard = 0;
    while (child >= 0 && child < WX_MAX_ELEMENTS && guard < WX_MAX_ELEMENTS) {
        wx_core_extent_walk(&wx_elements[child], root_abs_x, root_abs_y, min_x, min_y, max_x, max_y);
        child = wx_elements[child].next_sibling_index;
        guard++;
    }
}

void wx_core_mark_element_dirty(const wx_element *element)
{
    if (element == 0 || !element->used) {
        return;
    }
    int grow = wx_paint_grow(element);
    int abs_x = wx_core_absolute_x(element);
    int abs_y = wx_core_absolute_y(element);
    wx_core_mark_rect(abs_x - grow, abs_y - grow, element->width + 2 * grow, element->height + 2 * grow);
    int child = element->first_child_index;
    int guard = 0;
    while (child >= 0 && child < WX_MAX_ELEMENTS && guard < WX_MAX_ELEMENTS) {
        wx_core_mark_element_dirty(&wx_elements[child]);
        child = wx_elements[child].next_sibling_index;
        guard++;
    }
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
    if (length <= 0 || length >= WX_MAX_NAME_LENGTH || width < 0 || height < 0 || thickness < 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    if (wx_core_find(name) != 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        if (!wx_elements[i].used) {
            wx_element *element = &wx_elements[i];
            wx_clear_element(element);
            for (int n = 0; n < length; n++) {
                element->name[n] = name[n];
            }
            element->name[length] = '\0';
            element->type = type;
            element->used = 1;
            element->visible = 1;
            element->x = x;
            element->y = y;
            element->width = width;
            element->height = height;
            element->depth = depth;
            element->color_rgba = color_rgba;
            element->thickness = thickness;
            element->sequence = wx_next_sequence++;
            wx_core_mark_element_dirty(element);
            return WX_OK;
        }
    }
    return WX_ERR_FULL;
}

static void wx_core_dispose_owned(wx_element *element)
{
    wx_core_free(element->image_path);
    wx_core_free(element->text);
    wx_core_free(element->font_path);
    wx_core_free(element->image_pixels);
    wx_core_free(element->surface_cache);
    wx_shadow_dispose(element);
    if (element->type == WX_EL_TEXT) {
        wx_text_dispose(element);
    }
}

static void wx_core_remove_subtree(wx_element *element)
{
    wx_core_mark_element_dirty(element);
    while (element->first_child_index >= 0 && element->first_child_index < WX_MAX_ELEMENTS) {
        wx_core_remove_subtree(&wx_elements[element->first_child_index]);
    }
    wx_core_detach(element);
    wx_core_dispose_owned(element);
    wx_clear_element(element);
}

int wx_core_remove(const char *name)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    wx_core_remove_subtree(element);
    return WX_OK;
}

static uint32_t wx_effective_color(const wx_element *element)
{
    uint32_t alpha = (element->color_rgba & 0xFFU) * (uint32_t)element->opacity / 255U;
    return (element->color_rgba & 0xFFFFFF00U) | alpha;
}

static wx_clip wx_core_build_clip(const wx_element *element, const wx_clip *base_clip, const wx_element *clip_stop, int origin_x, int origin_y)
{
    wx_clip clip = *base_clip;
    if (element == clip_stop) {
        return clip;
    }
    const wx_element *ancestor = wx_parent_of(element);
    int guard = 0;
    while (ancestor != 0 && guard < WX_MAX_ELEMENTS) {
        if (ancestor->overflow == WX_OVERFLOW_HIDDEN) {
            int ancestor_x = wx_core_absolute_x(ancestor) - origin_x;
            int ancestor_y = wx_core_absolute_y(ancestor) - origin_y;
            int clipped_x0 = clip.x > ancestor_x ? clip.x : ancestor_x;
            int clipped_y0 = clip.y > ancestor_y ? clip.y : ancestor_y;
            int clip_x1 = clip.x + clip.width < ancestor_x + ancestor->width ? clip.x + clip.width : ancestor_x + ancestor->width;
            int clip_y1 = clip.y + clip.height < ancestor_y + ancestor->height ? clip.y + clip.height : ancestor_y + ancestor->height;
            clip.x = clipped_x0;
            clip.y = clipped_y0;
            clip.width = clip_x1 > clipped_x0 ? clip_x1 - clipped_x0 : 0;
            clip.height = clip_y1 > clipped_y0 ? clip_y1 - clipped_y0 : 0;
            int has_radius = ancestor->border_radius[0] > 0 || ancestor->border_radius[1] > 0 || ancestor->border_radius[2] > 0 || ancestor->border_radius[3] > 0;
            if (!clip.rounded && has_radius) {
                clip.rounded = 1;
                clip.rx = ancestor_x;
                clip.ry = ancestor_y;
                clip.rw = ancestor->width;
                clip.rh = ancestor->height;
                for (int r = 0; r < 4; r++) {
                    clip.radii[r] = ancestor->border_radius[r];
                }
            }
        }
        if (ancestor == clip_stop) {
            break;
        }
        ancestor = wx_parent_of(ancestor);
        guard++;
    }
    return clip;
}

static void wx_core_draw_element(wx_element *element, uint32_t *__restrict__ framebuffer, int framebuffer_width, int framebuffer_height, const wx_clip *base_clip, const wx_element *clip_stop, int origin_x, int origin_y)
{
    wx_clip clip = wx_core_build_clip(element, base_clip, clip_stop, origin_x, origin_y);
    int abs_x = wx_core_absolute_x(element) - origin_x;
    int abs_y = wx_core_absolute_y(element) - origin_y;
    uint32_t color = wx_effective_color(element);
    wx_gradient gradient_value;
    const wx_gradient *gradient = 0;
    if (element->has_gradient) {
        gradient_value.enabled = 1;
        gradient_value.angle = element->gradient_angle;
        gradient_value.start = (element->gradient_start & 0xFFFFFF00U) | ((element->gradient_start & 0xFFU) * (uint32_t)element->opacity / 255U);
        gradient_value.end = (element->gradient_end & 0xFFFFFF00U) | ((element->gradient_end & 0xFFU) * (uint32_t)element->opacity / 255U);
        gradient = &gradient_value;
    }
    if (element->has_shadow && (element->type == WX_EL_RECTANGLE || element->type == WX_EL_CONTAINER)) {
        wx_shadow_draw(element, framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y);
    }
    int has_radius = element->border_radius[0] > 0 || element->border_radius[1] > 0 || element->border_radius[2] > 0 || element->border_radius[3] > 0;
    switch (element->type) {
        case WX_EL_RECTANGLE:
        case WX_EL_CONTAINER:
            if (has_radius) {
                wx_raster_fill_rounded_rectangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->border_radius, color, gradient);
            } else {
                wx_raster_fill_rectangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient);
            }
            if (element->outline_thickness > 0) {
                wx_raster_draw_outline(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->border_radius, element->outline_offset, element->outline_thickness, element->outline_angle, (element->outline_start & 0xFFFFFF00U) | ((element->outline_start & 0xFFU) * (uint32_t)element->opacity / 255U), (element->outline_end & 0xFFFFFF00U) | ((element->outline_end & 0xFFU) * (uint32_t)element->opacity / 255U));
            }
            break;
        case WX_EL_CIRCLE:
            wx_raster_fill_circle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient);
            break;
        case WX_EL_TRIANGLE:
            wx_raster_fill_triangle(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient);
            break;
        case WX_EL_HEXAGON:
            wx_raster_fill_hexagon(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, color, gradient);
            break;
        case WX_EL_LINE:
            wx_raster_draw_line(framebuffer, framebuffer_width, framebuffer_height, &clip, abs_x, abs_y, element->width, element->height, element->thickness, color, gradient);
            break;
        case WX_EL_IMAGE:
            if (element->image_pixels != 0) {
                wx_raster_draw_image(framebuffer, framebuffer_width, framebuffer_height, &clip, element->image_pixels, element->image_width, element->image_height, abs_x, abs_y, element->width, element->height, element->border_radius, element->opacity);
            }
            break;
        case WX_EL_TEXT:
            wx_text_draw(element, framebuffer, framebuffer_width, framebuffer_height, &clip, origin_x, origin_y);
            break;
        default:
            break;
    }
}

static int wx_core_render_subtree_to_cache_with_order(wx_element *root, const int *order, int count)
{
    int root_abs_x = wx_core_absolute_x(root);
    int root_abs_y = wx_core_absolute_y(root);
    int min_x = 0;
    int min_y = 0;
    int max_x = root->width;
    int max_y = root->height;
    wx_core_extent_walk(root, root_abs_x, root_abs_y, &min_x, &min_y, &max_x, &max_y);
    int cache_width = max_x - min_x;
    int cache_height = max_y - min_y;
    if (cache_width <= 0 || cache_height <= 0 || cache_width > 2048 || cache_height > 2048) {
        return 0;
    }
    if (root->surface_cache == 0 || root->surface_width != cache_width || root->surface_height != cache_height || root->surface_origin_x != min_x || root->surface_origin_y != min_y) {
        wx_core_free(root->surface_cache);
        root->surface_cache = (uint32_t *)wx_core_alloc((size_t)cache_width * (size_t)cache_height * sizeof(uint32_t));
        root->surface_width = cache_width;
        root->surface_height = cache_height;
        root->surface_origin_x = min_x;
        root->surface_origin_y = min_y;
        if (root->surface_cache == 0) {
            root->surface_valid = 0;
            return 0;
        }
    }
    for (int i = 0; i < cache_width * cache_height; i++) {
        root->surface_cache[i] = 0U;
    }
    wx_clip cache_clip;
    cache_clip.x = 0;
    cache_clip.y = 0;
    cache_clip.width = cache_width;
    cache_clip.height = cache_height;
    cache_clip.rounded = 0;
    cache_clip.rx = 0;
    cache_clip.ry = 0;
    cache_clip.rw = 0;
    cache_clip.rh = 0;
    for (int r = 0; r < 4; r++) {
        cache_clip.radii[r] = 0;
    }
    int origin_x = root_abs_x + min_x;
    int origin_y = root_abs_y + min_y;
    for (int i = 0; i < count; i++) {
        wx_element *element = &wx_elements[order[i]];
        if (!element->visible) {
            continue;
        }
        if (element != root && !wx_core_is_descendant(element, root)) {
            continue;
        }
        wx_core_draw_element(element, root->surface_cache, cache_width, cache_height, &cache_clip, root, origin_x, origin_y);
    }
    return 1;
}

static void wx_core_blit_surface(wx_element *root, const wx_clip *clip)
{
    int origin_x = wx_core_absolute_x(root) + root->surface_origin_x;
    int origin_y = wx_core_absolute_y(root) + root->surface_origin_y;
    int x0 = origin_x > clip->x ? origin_x : clip->x;
    int y0 = origin_y > clip->y ? origin_y : clip->y;
    int x1 = origin_x + root->surface_width < clip->x + clip->width ? origin_x + root->surface_width : clip->x + clip->width;
    int y1 = origin_y + root->surface_height < clip->y + clip->height ? origin_y + root->surface_height : clip->y + clip->height;
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > wx_screen_width) {
        x1 = wx_screen_width;
    }
    if (y1 > wx_screen_height) {
        y1 = wx_screen_height;
    }
    for (int gy = y0; gy < y1; gy++) {
        for (int gx = x0; gx < x1; gx++) {
            if (!wx_raster_point_in_clip(clip, gx, gy)) {
                continue;
            }
            uint32_t pixel = root->surface_cache[(gy - origin_y) * root->surface_width + (gx - origin_x)];
            uint32_t alpha = (pixel >> 24) & 0xFFU;
            if (alpha == 255U) {
                wx_backbuffer[gy * wx_screen_width + gx] = pixel;
            } else if (alpha != 0U) {
                uint32_t color = (((pixel >> 16) & 0xFFU) << 24) | (((pixel >> 8) & 0xFFU) << 16) | ((pixel & 0xFFU) << 8) | alpha;
                wx_raster_blend_pixel(wx_backbuffer, wx_screen_width, gx, gy, color);
            }
        }
    }
}

static uint32_t wx_render_counter = 0;

int wx_core_render(void)
{
    if (!wx_initialized || wx_backbuffer == 0) {
        return WX_ERR_NOT_INITIALIZED;
    }
    if (wx_dirty_count == 0) {
        return WX_OK;
    }
    int order[WX_MAX_ELEMENTS];
    int count = 0;
    for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
        if (wx_elements[i].used) {
            order[count] = i;
            count++;
        }
    }
    for (int i = 1; i < count; i++) {
        int current = order[i];
        int j = i - 1;
        while (j >= 0) {
            wx_element *a = &wx_elements[order[j]];
            wx_element *b = &wx_elements[current];
            int after = a->depth > b->depth || (a->depth == b->depth && a->sequence > b->sequence);
            if (!after) {
                break;
            }
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = current;
    }
    int rect_count = wx_dirty_count;
    for (int r = 0; r < rect_count; r++) {
        wx_dirty_rect dirty = wx_rects[r];
        uint64_t profile_begin = wx_profile_rdtsc();
        wx_raster_clear_rect(wx_backbuffer, wx_screen_width, wx_screen_height, dirty.x, dirty.y, dirty.width, dirty.height);
        wx_profile_values[WX_PROFILE_CLEAR] += wx_profile_rdtsc() - profile_begin;
        profile_begin = wx_profile_rdtsc();
        wx_render_counter++;
        if (wx_render_counter == 0U) {
            for (int i = 0; i < WX_MAX_ELEMENTS; i++) {
                wx_elements[i].cache_stamp = 0;
            }
            wx_render_counter = 1U;
        }
        int stamp = (int)wx_render_counter;
        wx_clip base_clip;
        base_clip.x = dirty.x;
        base_clip.y = dirty.y;
        base_clip.width = dirty.width;
        base_clip.height = dirty.height;
        base_clip.rounded = 0;
        base_clip.rx = 0;
        base_clip.ry = 0;
        base_clip.rw = 0;
        base_clip.rh = 0;
        for (int rr = 0; rr < 4; rr++) {
            base_clip.radii[rr] = 0;
        }
        uint64_t profile_blit_begin = 0;
        uint64_t profile_blit_elapsed = 0;
        for (int i = 0; i < count; i++) {
            wx_element *element = &wx_elements[order[i]];
            if (!element->visible) {
                continue;
            }
            if (element->cache_stamp == stamp) {
                continue;
            }
            int grow = wx_paint_grow(element);
            int abs_x = wx_core_absolute_x(element);
            int abs_y = wx_core_absolute_y(element);
            if (abs_x + element->width + grow <= dirty.x || abs_y + element->height + grow <= dirty.y || abs_x - grow >= dirty.x + dirty.width || abs_y - grow >= dirty.y + dirty.height) {
                continue;
            }
            if (wx_core_is_cache_root(element)) {
                if (!element->surface_valid || element->surface_needs_update) {
                    if (wx_core_render_subtree_to_cache_with_order(element, order, count)) {
                        element->surface_valid = 1;
                        element->surface_needs_update = 0;
                    }
                }
                if (element->surface_valid && element->surface_cache != 0) {
                    wx_clip clip = wx_core_build_clip(element, &base_clip, 0, 0, 0);
                    profile_blit_begin = wx_profile_rdtsc();
                    wx_core_blit_surface(element, &clip);
                    profile_blit_elapsed += wx_profile_rdtsc() - profile_blit_begin;
                    wx_core_stamp_subtree(element, stamp);
                    continue;
                }
            }
            wx_core_draw_element(element, wx_backbuffer, wx_screen_width, wx_screen_height, &base_clip, 0, 0, 0);
        }
        wx_profile_values[WX_PROFILE_DRAW] += (wx_profile_rdtsc() - profile_begin) - profile_blit_elapsed;
        wx_profile_values[WX_PROFILE_BLIT] += profile_blit_elapsed;
        profile_begin = wx_profile_rdtsc();
        if (wx_config.flush != 0) {
            wx_config.flush(wx_backbuffer, wx_screen_width, wx_screen_height, wx_screen_width, dirty.x, dirty.y, dirty.width, dirty.height);
        }
        wx_profile_values[WX_PROFILE_FLUSH] += wx_profile_rdtsc() - profile_begin;
    }
    wx_dirty_count = 0;
    return WX_OK;
}

