/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../wx_core.h"

static int wx_property_equals(const char *a, const char *b)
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

static int wx_clamp_int_range(int value, int low, int high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

int wx_core_edit_property(wx_element *element, const char *property, va_list args)
{
    if (element == 0 || property == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    wx_core_mark_element_dirty(element);
    int status = WX_OK;
    if (wx_property_equals(property, "x")) {
        element->x = va_arg(args, int);
    } else if (wx_property_equals(property, "y")) {
        element->y = va_arg(args, int);
    } else if (wx_property_equals(property, "position")) {
        element->x = va_arg(args, int);
        element->y = va_arg(args, int);
    } else if (wx_property_equals(property, "width")) {
        int value = va_arg(args, int);
        if (value < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->width = value;
        }
    } else if (wx_property_equals(property, "height")) {
        int value = va_arg(args, int);
        if (value < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->height = value;
        }
    } else if (wx_property_equals(property, "depth") || wx_property_equals(property, "zindex")) {
        element->depth = va_arg(args, int);
    } else if (wx_property_equals(property, "color")) {
        element->color_rgba = va_arg(args, uint32_t);
    } else if (wx_property_equals(property, "opacity")) {
        element->opacity = wx_clamp_int_range(va_arg(args, int), 0, 255);
    } else if (wx_property_equals(property, "borderradius")) {
        for (int i = 0; i < 4; i++) {
            int value = va_arg(args, int);
            element->border_radius[i] = value < 0 ? 0 : value;
        }
    } else if (wx_property_equals(property, "thickness")) {
        int value = va_arg(args, int);
        if (value < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->thickness = value;
        }
    } else if (wx_property_equals(property, "overflow")) {
        int value = va_arg(args, int);
        if (value != WX_OVERFLOW_HIDDEN && value != WX_OVERFLOW_VISIBLE) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->overflow = value;
        }
    } else if (wx_property_equals(property, "origin")) {
        int value = va_arg(args, int);
        if (value < 0 || value > 8) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->origin = value;
        }
    } else if (wx_property_equals(property, "scale")) {
        double value = va_arg(args, double);
        if (value <= 0.0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->scale = value;
        }
    } else if (wx_property_equals(property, "rotation")) {
        element->rotation = va_arg(args, double);
    } else if (wx_property_equals(property, "outline")) {
        int thickness = va_arg(args, int);
        double angle = va_arg(args, double);
        uint32_t start = va_arg(args, uint32_t);
        uint32_t end = va_arg(args, uint32_t);
        if (thickness < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->outline_thickness = thickness;
            element->outline_angle = angle;
            element->outline_start = start;
            element->outline_end = end;
        }
    } else if (wx_property_equals(property, "outline-offset")) {
        element->outline_offset = va_arg(args, int);
    } else if (wx_property_equals(property, "gradient")) {
        element->gradient_angle = va_arg(args, double);
        element->gradient_start = va_arg(args, uint32_t);
        element->gradient_end = va_arg(args, uint32_t);
        element->has_gradient = 1;
    } else if (wx_property_equals(property, "shadow")) {
        int offset_x = va_arg(args, int);
        int offset_y = va_arg(args, int);
        int blur = va_arg(args, int);
        int spread = va_arg(args, int);
        uint32_t color = va_arg(args, uint32_t);
        element->has_shadow = 1;
        element->shadow_offset_x = offset_x;
        element->shadow_offset_y = offset_y;
        element->shadow_blur = blur < 0 ? 0 : blur;
        element->shadow_spread = spread;
        element->shadow_color = color;
    } else if (wx_property_equals(property, "blur")) {
        int value = va_arg(args, int);
        if (value < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->blur_radius = value;
        }
    } else if (wx_property_equals(property, "backdrop-blur")) {
        int value = va_arg(args, int);
        if (value < 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->backdrop_blur = value;
        }
    } else if (wx_property_equals(property, "font-size")) {
        int value = va_arg(args, int);
        if (value <= 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            element->font_size = value;
        }
    } else if (wx_property_equals(property, "text")) {
        const char *value = va_arg(args, const char *);
        if (element->type != WX_EL_TEXT) {
            status = WX_ERR_UNSUPPORTED;
        } else if (value == 0) {
            status = WX_ERR_INVALID_ARGUMENT;
        } else {
            char *copy = wx_core_copy_string(value);
            if (copy == 0) {
                status = WX_ERR_INVALID_ARGUMENT;
            } else {
                wx_core_free(element->text);
                element->text = copy;
            }
        }
    } else if (wx_property_equals(property, "parent")) {
        const char *parent_name = va_arg(args, const char *);
        status = wx_core_set_parent(element, parent_name);
    } else if (wx_property_equals(property, "absolute-x")) {
        int value = va_arg(args, int);
        int parent_x = wx_core_absolute_x(element) - element->x;
        element->x = value - parent_x;
    } else if (wx_property_equals(property, "absolute-y")) {
        int value = va_arg(args, int);
        int parent_y = wx_core_absolute_y(element) - element->y;
        element->y = value - parent_y;
    } else if (wx_property_equals(property, "draggable") || wx_property_equals(property, "resizable") || wx_property_equals(property, "drag-hitbox") || wx_property_equals(property, "resize-hitbox") || wx_property_equals(property, "resize-corner-hitbox") || wx_property_equals(property, "min-width") || wx_property_equals(property, "min-height") || wx_property_equals(property, "max-width") || wx_property_equals(property, "max-height")) {
        status = WX_ERR_UNSUPPORTED;
    } else {
        status = WX_ERR_UNSUPPORTED;
    }
    wx_core_mark_element_dirty(element);
    return status;
}

int wx_core_get_property(const char *name, const char *property, void *out_value)
{
    if (name == 0 || property == 0 || out_value == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (wx_property_equals(property, "x")) {
        *(int *)out_value = element->x;
    } else if (wx_property_equals(property, "absolute-x")) {
        *(int *)out_value = wx_core_absolute_x(element);
    } else if (wx_property_equals(property, "y")) {
        *(int *)out_value = element->y;
    } else if (wx_property_equals(property, "absolute-y")) {
        *(int *)out_value = wx_core_absolute_y(element);
    } else if (wx_property_equals(property, "width")) {
        *(int *)out_value = element->width;
    } else if (wx_property_equals(property, "height")) {
        *(int *)out_value = element->height;
    } else if (wx_property_equals(property, "depth") || wx_property_equals(property, "zindex")) {
        *(int *)out_value = element->depth;
    } else if (wx_property_equals(property, "color")) {
        *(uint32_t *)out_value = element->color_rgba;
    } else if (wx_property_equals(property, "opacity")) {
        *(int *)out_value = element->opacity;
    } else if (wx_property_equals(property, "borderradius")) {
        int *values = (int *)out_value;
        for (int i = 0; i < 4; i++) {
            values[i] = element->border_radius[i];
        }
    } else if (wx_property_equals(property, "thickness")) {
        *(int *)out_value = element->thickness;
    } else if (wx_property_equals(property, "overflow")) {
        *(int *)out_value = element->overflow;
    } else if (wx_property_equals(property, "origin")) {
        *(int *)out_value = element->origin;
    } else if (wx_property_equals(property, "scale")) {
        *(double *)out_value = element->scale;
    } else if (wx_property_equals(property, "rotation")) {
        *(double *)out_value = element->rotation;
    } else if (wx_property_equals(property, "outline-thickness")) {
        *(int *)out_value = element->outline_thickness;
    } else if (wx_property_equals(property, "outline-offset")) {
        *(int *)out_value = element->outline_offset;
    } else if (wx_property_equals(property, "outline-angle")) {
        *(double *)out_value = element->outline_angle;
    } else if (wx_property_equals(property, "outline-start")) {
        *(uint32_t *)out_value = element->outline_start;
    } else if (wx_property_equals(property, "outline-end")) {
        *(uint32_t *)out_value = element->outline_end;
    } else if (wx_property_equals(property, "gradient-angle")) {
        *(double *)out_value = element->gradient_angle;
    } else if (wx_property_equals(property, "gradient-start")) {
        *(uint32_t *)out_value = element->gradient_start;
    } else if (wx_property_equals(property, "gradient-end")) {
        *(uint32_t *)out_value = element->gradient_end;
    } else if (wx_property_equals(property, "has-gradient")) {
        *(int *)out_value = element->has_gradient;
    } else if (wx_property_equals(property, "has-shadow")) {
        *(int *)out_value = element->has_shadow;
    } else if (wx_property_equals(property, "shadow-blur")) {
        *(int *)out_value = element->shadow_blur;
    } else if (wx_property_equals(property, "shadow-color")) {
        *(uint32_t *)out_value = element->shadow_color;
    } else if (wx_property_equals(property, "blur")) {
        *(int *)out_value = element->blur_radius;
    } else if (wx_property_equals(property, "backdrop-blur")) {
        *(int *)out_value = element->backdrop_blur;
    } else if (wx_property_equals(property, "font-size")) {
        *(int *)out_value = element->font_size;
    } else if (wx_property_equals(property, "text")) {
        *(const char **)out_value = element->text;
    } else if (wx_property_equals(property, "draggable")) {
        *(int *)out_value = element->draggable;
    } else if (wx_property_equals(property, "resizable")) {
        *(int *)out_value = element->resizable;
    } else {
        return WX_ERR_UNSUPPORTED;
    }
    return WX_OK;
}

int wx_get_property(const char *name, const char *property, void *out_value)
{
    return wx_core_get_property(name, property, out_value);
}
