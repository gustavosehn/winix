/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../wx_core.h"
#include "../../material/text/wx_text.h"

static bool wx_property_equals(const char *a, const char *b)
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

int wx_core_edit(const char *name, const char *property, va_list args)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (property == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    wx_core_mark_element_dirty(element);
    if (wx_property_equals(property, "x")) {
        element->x = va_arg(args, int);
    } else if (wx_property_equals(property, "y")) {
        element->y = va_arg(args, int);
    } else if (wx_property_equals(property, "position")) {
        int new_x = va_arg(args, int);
        int new_y = va_arg(args, int);
        element->x = new_x;
        element->y = new_y;
    } else if (wx_property_equals(property, "width")) {
        int value = va_arg(args, int);
        if (value < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->width = value;
    } else if (wx_property_equals(property, "height")) {
        int value = va_arg(args, int);
        if (value < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->height = value;
    } else if (wx_property_equals(property, "depth") || wx_property_equals(property, "zindex")) {
        element->depth = va_arg(args, int);
    } else if (wx_property_equals(property, "visible")) {
        element->visible = va_arg(args, int) != 0;
    } else if (wx_property_equals(property, "color") || wx_property_equals(property, "background-color")) {
        element->color_rgba = (uint32_t)va_arg(args, unsigned int);
    } else if (wx_property_equals(property, "thickness")) {
        int value = va_arg(args, int);
        if (element->type != WX_ELEMENT_LINE) {
            return WX_ERR_UNSUPPORTED;
        }
        element->thickness = value;
    } else if (wx_property_equals(property, "borderradius") || wx_property_equals(property, "border-radius")) {
        int tl = va_arg(args, int);
        int tr = va_arg(args, int);
        int br = va_arg(args, int);
        int bl = va_arg(args, int);
        if (tl < 0 || tr < 0 || br < 0 || bl < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->border_radius[0] = tl;
        element->border_radius[1] = tr;
        element->border_radius[2] = br;
        element->border_radius[3] = bl;
    } else if (wx_property_equals(property, "opacity")) {
        int value = va_arg(args, int);
        if (value < 0 || value > 255) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->opacity = value;
    } else if (wx_property_equals(property, "overflow")) {
        int value = va_arg(args, int);
        if (value != WX_OVERFLOW_HIDDEN && value != WX_OVERFLOW_VISIBLE) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->overflow = value;
    } else if (wx_property_equals(property, "origin")) {
        int value = va_arg(args, int);
        if (value < WX_ORIGIN_TOP_LEFT || value > WX_ORIGIN_BOTTOM_RIGHT) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->origin = value;
    } else if (wx_property_equals(property, "scale")) {
        double value = va_arg(args, double);
        if (!(value > 0.0)) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->scale = value;
    } else if (wx_property_equals(property, "rotation")) {
        element->rotation = va_arg(args, double);
    } else if (wx_property_equals(property, "outline")) {
        int thickness = va_arg(args, int);
        double angle = va_arg(args, double);
        uint32_t start = (uint32_t)va_arg(args, unsigned int);
        uint32_t end = (uint32_t)va_arg(args, unsigned int);
        if (thickness < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->outline_thickness = thickness;
        element->outline_angle = angle;
        element->outline_color_start = start;
        element->outline_color_end = end;
    } else if (wx_property_equals(property, "outline-thickness")) {
        int value = va_arg(args, int);
        if (value < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->outline_thickness = value;
    } else if (wx_property_equals(property, "outline-angle")) {
        element->outline_angle = va_arg(args, double);
    } else if (wx_property_equals(property, "outline-color-start")) {
        element->outline_color_start = (uint32_t)va_arg(args, unsigned int);
    } else if (wx_property_equals(property, "outline-color-end")) {
        element->outline_color_end = (uint32_t)va_arg(args, unsigned int);
    } else if (wx_property_equals(property, "outline-offset")) {
        element->outline_offset = va_arg(args, int);
    } else if (wx_property_equals(property, "font-size")) {
        int value = va_arg(args, int);
        if (element->type != WX_ELEMENT_TEXT) {
            return WX_ERR_UNSUPPORTED;
        }
        if (value <= 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->font_size = value;
        wx_text_refresh_metrics(element);
    } else if (wx_property_equals(property, "text")) {
        const char *value = va_arg(args, const char *);
        if (element->type != WX_ELEMENT_TEXT) {
            return WX_ERR_UNSUPPORTED;
        }
        if (value == 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        int length = 0;
        while (value[length] != '\0') {
            length++;
        }
        char *copy = (char *)wx_core_alloc((size_t)length + 1U);
        if (copy == 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        for (int i = 0; i < length; i++) {
            copy[i] = value[i];
        }
        copy[length] = '\0';
        wx_core_free(element->text);
        element->text = copy;
        wx_text_refresh_metrics(element);
    } else if (wx_property_equals(property, "parent")) {
        const char *value = va_arg(args, const char *);
        int status = wx_core_set_parent(element, value);
        if (status != WX_OK) {
            return status;
        }
    } else if (wx_property_equals(property, "gradient")) {
        double angle = va_arg(args, double);
        uint32_t start = (uint32_t)va_arg(args, unsigned int);
        uint32_t end = (uint32_t)va_arg(args, unsigned int);
        element->gradient_angle = angle;
        element->gradient_start = start;
        element->gradient_end = end;
        element->has_gradient = 1;
    } else if (wx_property_equals(property, "gradient-angle")) {
        element->gradient_angle = va_arg(args, double);
        element->has_gradient = 1;
    } else if (wx_property_equals(property, "gradient-color-start")) {
        element->gradient_start = (uint32_t)va_arg(args, unsigned int);
        element->has_gradient = 1;
    } else if (wx_property_equals(property, "gradient-color-end")) {
        element->gradient_end = (uint32_t)va_arg(args, unsigned int);
        element->has_gradient = 1;
    } else if (wx_property_equals(property, "box-shadow")) {
        int offset_x = va_arg(args, int);
        int offset_y = va_arg(args, int);
        int blur = va_arg(args, int);
        int spread = va_arg(args, int);
        uint32_t color = (uint32_t)va_arg(args, unsigned int);
        if (blur < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->shadow_offset_x = offset_x;
        element->shadow_offset_y = offset_y;
        element->shadow_blur = blur;
        element->shadow_spread = spread;
        element->shadow_color = color;
        element->has_shadow = 1;
    } else if (wx_property_equals(property, "shadow-offset-x")) {
        element->shadow_offset_x = va_arg(args, int);
        element->has_shadow = 1;
    } else if (wx_property_equals(property, "shadow-offset-y")) {
        element->shadow_offset_y = va_arg(args, int);
        element->has_shadow = 1;
    } else if (wx_property_equals(property, "shadow-blur")) {
        int value = va_arg(args, int);
        if (value < 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        element->shadow_blur = value;
        element->has_shadow = 1;
    } else if (wx_property_equals(property, "shadow-spread")) {
        element->shadow_spread = va_arg(args, int);
        element->has_shadow = 1;
    } else if (wx_property_equals(property, "shadow-color")) {
        element->shadow_color = (uint32_t)va_arg(args, unsigned int);
        element->has_shadow = 1;
    } else {
        return WX_ERR_UNSUPPORTED;
    }
    if (wx_property_equals(property, "x") || wx_property_equals(property, "y") || wx_property_equals(property, "position")) {
        wx_core_invalidate_cache_chain(element, 0);
    } else if (!wx_property_equals(property, "parent")) {
        wx_core_invalidate_cache_chain(element, 1);
    }
    wx_core_bump_abs_generation();
    if (wx_property_equals(property, "depth") || wx_property_equals(property, "zindex")) {
        wx_core_invalidate_order();
    }
    wx_core_mark_element_dirty(element);
    return WX_OK;
}

int wx_core_get_property(const char *name, const char *property, void *out_value)
{
    wx_element *element = wx_core_find(name);
    if (element == 0) {
        return WX_ERR_NOT_FOUND;
    }
    if (property == 0 || out_value == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    if (wx_property_equals(property, "x")) {
        *(int *)out_value = element->x;
    } else if (wx_property_equals(property, "y")) {
        *(int *)out_value = element->y;
    } else if (wx_property_equals(property, "position")) {
        int *out = (int *)out_value;
        out[0] = element->x;
        out[1] = element->y;
    } else if (wx_property_equals(property, "width")) {
        *(int *)out_value = element->width;
    } else if (wx_property_equals(property, "height")) {
        *(int *)out_value = element->height;
    } else if (wx_property_equals(property, "depth") || wx_property_equals(property, "zindex")) {
        *(int *)out_value = element->depth;
    } else if (wx_property_equals(property, "visible")) {
        *(int *)out_value = element->visible ? 1 : 0;
    } else if (wx_property_equals(property, "color") || wx_property_equals(property, "background-color")) {
        *(uint32_t *)out_value = element->color_rgba;
    } else if (wx_property_equals(property, "thickness")) {
        *(int *)out_value = element->thickness;
    } else if (wx_property_equals(property, "borderradius") || wx_property_equals(property, "border-radius")) {
        int *out = (int *)out_value;
        out[0] = element->border_radius[0];
        out[1] = element->border_radius[1];
        out[2] = element->border_radius[2];
        out[3] = element->border_radius[3];
    } else if (wx_property_equals(property, "opacity")) {
        *(int *)out_value = element->opacity;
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
    } else if (wx_property_equals(property, "outline-angle")) {
        *(double *)out_value = element->outline_angle;
    } else if (wx_property_equals(property, "outline-color-start")) {
        *(uint32_t *)out_value = element->outline_color_start;
    } else if (wx_property_equals(property, "outline-color-end")) {
        *(uint32_t *)out_value = element->outline_color_end;
    } else if (wx_property_equals(property, "outline-offset")) {
        *(int *)out_value = element->outline_offset;
    } else if (wx_property_equals(property, "font-size")) {
        *(int *)out_value = element->font_size;
    } else if (wx_property_equals(property, "text")) {
        *(const char **)out_value = element->text;
    } else if (wx_property_equals(property, "parent")) {
        const wx_element *parent = wx_core_parent_of(element);
        *(const char **)out_value = parent != 0 ? parent->name : 0;
    } else if (wx_property_equals(property, "absolute-x")) {
        *(int *)out_value = wx_core_absolute_x(element);
    } else if (wx_property_equals(property, "absolute-y")) {
        *(int *)out_value = wx_core_absolute_y(element);
    } else if (wx_property_equals(property, "gradient-angle")) {
        *(double *)out_value = element->gradient_angle;
    } else if (wx_property_equals(property, "gradient-color-start")) {
        *(uint32_t *)out_value = element->gradient_start;
    } else if (wx_property_equals(property, "gradient-color-end")) {
        *(uint32_t *)out_value = element->gradient_end;
    } else if (wx_property_equals(property, "shadow-offset-x")) {
        *(int *)out_value = element->shadow_offset_x;
    } else if (wx_property_equals(property, "shadow-offset-y")) {
        *(int *)out_value = element->shadow_offset_y;
    } else if (wx_property_equals(property, "shadow-blur")) {
        *(int *)out_value = element->shadow_blur;
    } else if (wx_property_equals(property, "shadow-spread")) {
        *(int *)out_value = element->shadow_spread;
    } else if (wx_property_equals(property, "shadow-color")) {
        *(uint32_t *)out_value = element->shadow_color;
    } else if (wx_property_equals(property, "image-width")) {
        *(int *)out_value = element->image_width;
    } else if (wx_property_equals(property, "image-height")) {
        *(int *)out_value = element->image_height;
    } else {
        return WX_ERR_UNSUPPORTED;
    }
    return WX_OK;
}

int wx_get_property(const char *name, const char *property, void *out_value)
{
    return wx_core_get_property(name, property, out_value);
}
