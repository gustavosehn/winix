/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../api/c/wx.h"
#include "../core/wx_core.h"
#include "globals.h"
#include "wx_compositor.h"

struct wx_key_entry {
    const char *name;
    int *pressed;
    int *down;
    int *released;
};

static wx_key_entry wx_key_table[] = {
    {"a", &key_a_pressed, &key_a_down, &key_a_released},
    {"b", &key_b_pressed, &key_b_down, &key_b_released},
    {"c", &key_c_pressed, &key_c_down, &key_c_released},
    {"d", &key_d_pressed, &key_d_down, &key_d_released},
    {"e", &key_e_pressed, &key_e_down, &key_e_released},
    {"f", &key_f_pressed, &key_f_down, &key_f_released},
    {"g", &key_g_pressed, &key_g_down, &key_g_released},
    {"h", &key_h_pressed, &key_h_down, &key_h_released},
    {"i", &key_i_pressed, &key_i_down, &key_i_released},
    {"j", &key_j_pressed, &key_j_down, &key_j_released},
    {"k", &key_k_pressed, &key_k_down, &key_k_released},
    {"l", &key_l_pressed, &key_l_down, &key_l_released},
    {"m", &key_m_pressed, &key_m_down, &key_m_released},
    {"n", &key_n_pressed, &key_n_down, &key_n_released},
    {"o", &key_o_pressed, &key_o_down, &key_o_released},
    {"p", &key_p_pressed, &key_p_down, &key_p_released},
    {"q", &key_q_pressed, &key_q_down, &key_q_released},
    {"r", &key_r_pressed, &key_r_down, &key_r_released},
    {"s", &key_s_pressed, &key_s_down, &key_s_released},
    {"t", &key_t_pressed, &key_t_down, &key_t_released},
    {"u", &key_u_pressed, &key_u_down, &key_u_released},
    {"v", &key_v_pressed, &key_v_down, &key_v_released},
    {"w", &key_w_pressed, &key_w_down, &key_w_released},
    {"x", &key_x_pressed, &key_x_down, &key_x_released},
    {"y", &key_y_pressed, &key_y_down, &key_y_released},
    {"z", &key_z_pressed, &key_z_down, &key_z_released},
    {"0", &key_0_pressed, &key_0_down, &key_0_released},
    {"1", &key_1_pressed, &key_1_down, &key_1_released},
    {"2", &key_2_pressed, &key_2_down, &key_2_released},
    {"3", &key_3_pressed, &key_3_down, &key_3_released},
    {"4", &key_4_pressed, &key_4_down, &key_4_released},
    {"5", &key_5_pressed, &key_5_down, &key_5_released},
    {"6", &key_6_pressed, &key_6_down, &key_6_released},
    {"7", &key_7_pressed, &key_7_down, &key_7_released},
    {"8", &key_8_pressed, &key_8_down, &key_8_released},
    {"9", &key_9_pressed, &key_9_down, &key_9_released},
    {"f1", &key_f1_pressed, &key_f1_down, &key_f1_released},
    {"f2", &key_f2_pressed, &key_f2_down, &key_f2_released},
    {"f3", &key_f3_pressed, &key_f3_down, &key_f3_released},
    {"f4", &key_f4_pressed, &key_f4_down, &key_f4_released},
    {"f5", &key_f5_pressed, &key_f5_down, &key_f5_released},
    {"f6", &key_f6_pressed, &key_f6_down, &key_f6_released},
    {"f7", &key_f7_pressed, &key_f7_down, &key_f7_released},
    {"f8", &key_f8_pressed, &key_f8_down, &key_f8_released},
    {"f9", &key_f9_pressed, &key_f9_down, &key_f9_released},
    {"f10", &key_f10_pressed, &key_f10_down, &key_f10_released},
    {"f11", &key_f11_pressed, &key_f11_down, &key_f11_released},
    {"f12", &key_f12_pressed, &key_f12_down, &key_f12_released},
    {"up", &key_up_pressed, &key_up_down, &key_up_released},
    {"down", &key_down_pressed, &key_down_down, &key_down_released},
    {"left", &key_left_pressed, &key_left_down, &key_left_released},
    {"right", &key_right_pressed, &key_right_down, &key_right_released},
    {"space", &key_space_pressed, &key_space_down, &key_space_released},
    {"enter", &key_enter_pressed, &key_enter_down, &key_enter_released},
    {"escape", &key_escape_pressed, &key_escape_down, &key_escape_released},
    {"tab", &key_tab_pressed, &key_tab_down, &key_tab_released},
    {"backspace", &key_backspace_pressed, &key_backspace_down, &key_backspace_released},
    {"delete", &key_delete_pressed, &key_delete_down, &key_delete_released},
    {"insert", &key_insert_pressed, &key_insert_down, &key_insert_released},
    {"home", &key_home_pressed, &key_home_down, &key_home_released},
    {"end", &key_end_pressed, &key_end_down, &key_end_released},
    {"page_up", &key_page_up_pressed, &key_page_up_down, &key_page_up_released},
    {"page_down", &key_page_down_pressed, &key_page_down_down, &key_page_down_released},
    {"caps_lock", &key_caps_lock_pressed, &key_caps_lock_down, &key_caps_lock_released},
    {"num_lock", &key_num_lock_pressed, &key_num_lock_down, &key_num_lock_released},
    {"scroll_lock", &key_scroll_lock_pressed, &key_scroll_lock_down, &key_scroll_lock_released},
    {"print_screen", &key_print_screen_pressed, &key_print_screen_down, &key_print_screen_released},
    {"pause", &key_pause_pressed, &key_pause_down, &key_pause_released},
    {"menu", &key_menu_pressed, &key_menu_down, &key_menu_released},
    {"shift", &key_shift_pressed, &key_shift_down, &key_shift_released},
    {"ctrl", &key_ctrl_pressed, &key_ctrl_down, &key_ctrl_released},
    {"alt", &key_alt_pressed, &key_alt_down, &key_alt_released},
    {"meta", &key_meta_pressed, &key_meta_down, &key_meta_released},
    {"minus", &key_minus_pressed, &key_minus_down, &key_minus_released},
    {"equal", &key_equal_pressed, &key_equal_down, &key_equal_released},
    {"left_bracket", &key_left_bracket_pressed, &key_left_bracket_down, &key_left_bracket_released},
    {"right_bracket", &key_right_bracket_pressed, &key_right_bracket_down, &key_right_bracket_released},
    {"semicolon", &key_semicolon_pressed, &key_semicolon_down, &key_semicolon_released},
    {"apostrophe", &key_apostrophe_pressed, &key_apostrophe_down, &key_apostrophe_released},
    {"comma", &key_comma_pressed, &key_comma_down, &key_comma_released},
    {"period", &key_period_pressed, &key_period_down, &key_period_released},
    {"slash", &key_slash_pressed, &key_slash_down, &key_slash_released},
    {"backslash", &key_backslash_pressed, &key_backslash_down, &key_backslash_released},
    {"grave", &key_grave_pressed, &key_grave_down, &key_grave_released},
};

static int wx_input_name_equals(const char *a, const char *b)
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

static wx_key_entry *wx_find_key(const char *name)
{
    if (name == 0) {
        return 0;
    }
    for (int i = 0; i < (int)(sizeof(wx_key_table) / sizeof(wx_key_table[0])); i++) {
        if (wx_input_name_equals(wx_key_table[i].name, name)) {
            return &wx_key_table[i];
        }
    }
    return 0;
}

static int wx_point_in_element(const wx_element *element)
{
    if (element == 0 || !element->visible) {
        return 0;
    }
    int abs_x = wx_core_absolute_x(element);
    int abs_y = wx_core_absolute_y(element);
    return mouse_x >= abs_x && mouse_x < abs_x + element->width && mouse_y >= abs_y && mouse_y < abs_y + element->height;
}

int wx_just_pressed(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && wx_point_in_element(element) && mouse_left_pressed != 0 ? 1 : 0;
}

int wx_is_pressed(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && wx_point_in_element(element) && mouse_left_down != 0 ? 1 : 0;
}

int wx_just_released(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && wx_point_in_element(element) && mouse_left_released != 0 ? 1 : 0;
}

int wx_is_released(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && mouse_left_down == 0 ? 1 : 0;
}

int wx_is_hovered(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && wx_point_in_element(element) ? 1 : 0;
}

int wx_just_entered(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && element->hovered_entered ? 1 : 0;
}

int wx_just_left(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 && element->hovered_left ? 1 : 0;
}

int wx_get_mouse_x(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 ? mouse_x - wx_core_absolute_x(element) : 0;
}

int wx_get_mouse_y(const char *name)
{
    wx_element *element = wx_core_find(name);
    return element != 0 ? mouse_y - wx_core_absolute_y(element) : 0;
}

int wx_key_down(const char *key)
{
    wx_key_entry *entry = wx_find_key(key);
    return entry != 0 && *entry->down != 0 ? 1 : 0;
}

int wx_key_just_pressed(const char *key)
{
    wx_key_entry *entry = wx_find_key(key);
    return entry != 0 && *entry->pressed != 0 ? 1 : 0;
}

int wx_key_just_released(const char *key)
{
    wx_key_entry *entry = wx_find_key(key);
    return entry != 0 && *entry->released != 0 ? 1 : 0;
}

static int wx_drag_index = -1;
static int wx_drag_mode = 0;
static int wx_drag_edges = 0;
static int wx_drag_start_mouse_x = 0;
static int wx_drag_start_mouse_y = 0;
static int wx_drag_start_x = 0;
static int wx_drag_start_y = 0;
static int wx_drag_start_width = 0;
static int wx_drag_start_height = 0;

int wx_compositor_drag_active(void)
{
    return wx_drag_index >= 0 ? 1 : 0;
}

static int wx_point_near_element(const wx_element *element)
{
    if (wx_point_in_element(element)) {
        return 1;
    }
    if (element == 0 || !element->resizable) {
        return 0;
    }
    int abs_x = wx_core_absolute_x(element);
    int abs_y = wx_core_absolute_y(element);
    int edge = element->resize_hitbox_edge;
    return mouse_x >= abs_x - edge && mouse_x < abs_x + element->width + edge && mouse_y >= abs_y - edge && mouse_y < abs_y + element->height + edge;
}

static int wx_drag_hit(const wx_element *element)
{
    int abs_x = wx_core_absolute_x(element);
    int abs_y = wx_core_absolute_y(element);
    int hitbox_x = abs_x + (element->drag_hitbox_custom ? element->drag_hitbox_offset_x : 0);
    int hitbox_y = abs_y + (element->drag_hitbox_custom ? element->drag_hitbox_offset_y : 0);
    int hitbox_width = element->drag_hitbox_custom ? element->drag_hitbox_width : element->width;
    int hitbox_height = element->drag_hitbox_custom ? element->drag_hitbox_height : (element->height < 30 ? element->height : 30);
    return mouse_x >= hitbox_x && mouse_x < hitbox_x + hitbox_width && mouse_y >= hitbox_y && mouse_y < hitbox_y + hitbox_height;
}

static int wx_resize_hit(const wx_element *element)
{
    int abs_x = wx_core_absolute_x(element);
    int abs_y = wx_core_absolute_y(element);
    int edge = element->resize_hitbox_edge;
    int corner = element->resize_corner_hitbox;
    int near_left = mouse_x < abs_x + corner;
    int near_right = mouse_x >= abs_x + element->width - corner;
    int near_top = mouse_y < abs_y + corner;
    int near_bottom = mouse_y >= abs_y + element->height - corner;
    int edges = 0;
    if ((near_left || near_right) && (near_top || near_bottom)) {
        if (near_left) {
            edges |= 1;
        }
        if (near_right) {
            edges |= 2;
        }
        if (near_top) {
            edges |= 4;
        }
        if (near_bottom) {
            edges |= 8;
        }
        return edges;
    }
    if (mouse_x < abs_x + edge) {
        edges |= 1;
    }
    if (mouse_x >= abs_x + element->width - edge) {
        edges |= 2;
    }
    if (mouse_y < abs_y + edge) {
        edges |= 4;
    }
    if (mouse_y >= abs_y + element->height - edge) {
        edges |= 8;
    }
    return edges;
}

void wx_compositor_update_input(void)
{
    if (wx_drag_index >= 0) {
        wx_element *drag_element = wx_core_element_at(wx_drag_index);
        if (drag_element == 0 || mouse_left_down == 0) {
            wx_drag_index = -1;
            wx_drag_mode = 0;
            wx_drag_edges = 0;
        } else if (wx_drag_mode == 1) {
            wx_core_mark_element_dirty(drag_element);
            drag_element->x = wx_drag_start_x + (mouse_x - wx_drag_start_mouse_x);
            drag_element->y = wx_drag_start_y + (mouse_y - wx_drag_start_mouse_y);
            wx_core_mark_element_dirty(drag_element);
        } else if (wx_drag_mode == 2) {
            int next_x = wx_drag_start_x;
            int next_y = wx_drag_start_y;
            int next_width = wx_drag_start_width;
            int next_height = wx_drag_start_height;
            int delta_x = mouse_x - wx_drag_start_mouse_x;
            int delta_y = mouse_y - wx_drag_start_mouse_y;
            if ((wx_drag_edges & 2) != 0) {
                next_width = wx_drag_start_width + delta_x;
            }
            if ((wx_drag_edges & 1) != 0) {
                next_width = wx_drag_start_width - delta_x;
                next_x = wx_drag_start_x + delta_x;
            }
            if ((wx_drag_edges & 8) != 0) {
                next_height = wx_drag_start_height + delta_y;
            }
            if ((wx_drag_edges & 4) != 0) {
                next_height = wx_drag_start_height - delta_y;
                next_y = wx_drag_start_y + delta_y;
            }
            int min_width = drag_element->min_width > 0 ? drag_element->min_width : 1;
            int min_height = drag_element->min_height > 0 ? drag_element->min_height : 1;
            if (next_width < min_width) {
                if ((wx_drag_edges & 1) != 0) {
                    next_x -= min_width - next_width;
                }
                next_width = min_width;
            }
            if (drag_element->max_width > 0 && next_width > drag_element->max_width) {
                if ((wx_drag_edges & 1) != 0) {
                    next_x += next_width - drag_element->max_width;
                }
                next_width = drag_element->max_width;
            }
            if (next_height < min_height) {
                if ((wx_drag_edges & 4) != 0) {
                    next_y -= min_height - next_height;
                }
                next_height = min_height;
            }
            if (drag_element->max_height > 0 && next_height > drag_element->max_height) {
                if ((wx_drag_edges & 4) != 0) {
                    next_y += next_height - drag_element->max_height;
                }
                next_height = drag_element->max_height;
            }
            wx_core_mark_element_dirty(drag_element);
            wx_core_invalidate_cache_chain(drag_element);
            drag_element->x = next_x;
            drag_element->y = next_y;
            drag_element->width = next_width;
            drag_element->height = next_height;
            wx_core_mark_element_dirty(drag_element);
        }
    } else if (mouse_left_pressed != 0) {
        int best_index = -1;
        int best_mode = 0;
        int best_edges = 0;
        int best_depth = 0;
        uint32_t best_sequence = 0;
        for (int i = 0; i < wx_core_element_count(); i++) {
            wx_element *element = wx_core_element_at(i);
            if (element == 0 || !wx_point_near_element(element)) {
                continue;
            }
            const wx_element *candidate = element;
            int guard = 0;
            while (candidate != 0 && guard < WX_MAX_ELEMENTS) {
                int candidate_abs_x = wx_core_absolute_x(candidate);
                int candidate_abs_y = wx_core_absolute_y(candidate);
                int inside = wx_point_near_element(candidate);
                if (inside) {
                    int edges = candidate->resizable ? wx_resize_hit(candidate) : 0;
                    int mode = 0;
                    if (edges != 0) {
                        mode = 2;
                    } else if (candidate->draggable && wx_drag_hit(candidate)) {
                        mode = 1;
                    }
                    if (mode != 0) {
                        int candidate_index = wx_core_index_of(candidate);
                        if (best_index < 0 || candidate->depth > best_depth || (candidate->depth == best_depth && candidate->sequence > best_sequence)) {
                            best_index = candidate_index;
                            best_mode = mode;
                            best_edges = edges;
                            best_depth = candidate->depth;
                            best_sequence = candidate->sequence;
                        }
                        break;
                    }
                }
                candidate = wx_core_parent(candidate);
                guard++;
            }
        }
        if (best_index >= 0) {
            wx_element *target = wx_core_element_at(best_index);
            wx_drag_index = best_index;
            wx_drag_mode = best_mode;
            wx_drag_edges = best_edges;
            wx_drag_start_mouse_x = mouse_x;
            wx_drag_start_mouse_y = mouse_y;
            wx_drag_start_x = target->x;
            wx_drag_start_y = target->y;
            wx_drag_start_width = target->width;
            wx_drag_start_height = target->height;
        }
    }
    for (int i = 0; i < wx_core_element_count(); i++) {
        wx_element *element = wx_core_element_at(i);
        if (element != 0) {
            int hovered_now = wx_point_in_element(element) ? 1 : 0;
            element->hovered_entered = hovered_now && !element->hovered_prev ? 1 : 0;
            element->hovered_left = !hovered_now && element->hovered_prev ? 1 : 0;
            element->hovered_prev = hovered_now;
        }
    }
}
