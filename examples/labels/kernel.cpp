/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>
#include "wx.h"
#include "globals.h"

static uint8_t heap_pool[16 * 1024 * 1024];
static size_t heap_top = 0;
static uint32_t frame_front[1024 * 768];
static uint32_t *framebuffer = 0;
static int framebuffer_pitch = 0;
static int framebuffer_width = 1024;
static int framebuffer_height = 768;

struct heap_block {
    size_t size;
    size_t used;
};

static void *kernel_alloc(size_t size)
{
    size = (size + 15U) & ~(size_t)15U;
    if (heap_top == 0) {
        heap_block *first = (heap_block *)heap_pool;
        first->size = sizeof(heap_pool) - sizeof(heap_block);
        first->used = 0;
        heap_top = sizeof(heap_pool);
    }
    uint8_t *cursor = heap_pool;
    while (cursor < heap_pool + heap_top) {
        heap_block *block = (heap_block *)cursor;
        if (block->size == 0) {
            return 0;
        }
        if (!block->used && block->size >= size) {
            if (block->size >= size + sizeof(heap_block) + 16U) {
                heap_block *rest = (heap_block *)(cursor + sizeof(heap_block) + size);
                rest->size = block->size - size - sizeof(heap_block);
                rest->used = 0;
                block->size = size;
            }
            block->used = 1;
            return cursor + sizeof(heap_block);
        }
        cursor += sizeof(heap_block) + block->size;
    }
    return 0;
}

static void kernel_free(void *ptr)
{
    if (ptr == 0) {
        return;
    }
    uint8_t *address = (uint8_t *)ptr;
    if (address < heap_pool || address >= heap_pool + heap_top) {
        return;
    }
    heap_block *block = (heap_block *)(address - sizeof(heap_block));
    block->used = 0;
}

extern "C" {
extern const unsigned char font_data[];
extern const unsigned char font_data_end[];
}

#include "logo_png.h"

static bool path_equals(const char *a, const char *b)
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

static void kernel_read_file(const char *path, void **out_data, size_t *out_size)
{
    *out_data = 0;
    *out_size = 0;
    if (path_equals(path, "logo.png")) {
        *out_data = (void *)logo_png;
        *out_size = sizeof(logo_png);
    } else if (path_equals(path, "arial.ttf")) {
        *out_data = (void *)font_data;
        *out_size = (size_t)(font_data_end - font_data);
    }
}

static void bochs_outw(uint16_t port, uint16_t value)
{
    __asm__ volatile("outw %0, %1" :: "a"(value), "Nd"(port));
}

static uint16_t bochs_inw(uint16_t port)
{
    uint16_t value = 0;
    __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static bool bochs_setup_framebuffer(void)
{
    bochs_outw(0x01CE, 0);
    uint16_t id = bochs_inw(0x01CF);
    if (id != 0xB0C0 && id != 0xB0C1 && id != 0xB0C2 && id != 0xB0C3 && id != 0xB0C4 && id != 0xB0C5) {
        return false;
    }
    bochs_outw(0x01CE, 4);
    bochs_outw(0x01CF, 0);
    bochs_outw(0x01CE, 1);
    bochs_outw(0x01CF, 1024);
    bochs_outw(0x01CE, 2);
    bochs_outw(0x01CF, 768);
    bochs_outw(0x01CE, 3);
    bochs_outw(0x01CF, 32);
    bochs_outw(0x01CE, 6);
    bochs_outw(0x01CF, 1024);
    bochs_outw(0x01CE, 4);
    bochs_outw(0x01CF, 0x41);
    framebuffer = (uint32_t *)(uintptr_t)0xFD000000U;
    framebuffer_pitch = 1024 * 4;
    framebuffer_width = 1024;
    framebuffer_height = 768;
    return true;
}

static void kernel_flush(const uint32_t *pixels, int width, int height, int stride, int x, int y, int dirty_width, int dirty_height)
{
    (void)width;
    (void)height;
    if (framebuffer == 0) {
        return;
    }
    if (dirty_width * dirty_height > 32768) {
        for (int row = 0; row < dirty_height; row++) {
            uint32_t *dst = (uint32_t *)((uint8_t *)framebuffer + (y + row) * framebuffer_pitch) + x;
            const uint32_t *src = pixels + (y + row) * stride + x;
            uint32_t *front = &frame_front[(y + row) * stride + x];
            for (int col = 0; col < dirty_width; col++) {
                front[col] = src[col];
                dst[col] = src[col];
            }
        }
        return;
    }
    for (int row = 0; row < dirty_height; row++) {
        uint32_t *dst = (uint32_t *)((uint8_t *)framebuffer + (y + row) * framebuffer_pitch) + x;
        const uint32_t *src = pixels + (y + row) * stride + x;
        uint32_t *front = &frame_front[(y + row) * stride + x];
        for (int col = 0; col < dirty_width; col++) {
            if (front[col] != src[col]) {
                front[col] = src[col];
                dst[col] = src[col];
            }
        }
    }
}

static void make_indexed_name(char *dst, const char *prefix, int value)
{
    int pos = 0;
    while (prefix[pos] != '\0') {
        dst[pos] = prefix[pos];
        pos++;
    }
    char reversed[12];
    int count = 0;
    if (value == 0) {
        reversed[count++] = '0';
    }
    while (value > 0) {
        reversed[count++] = (char)('0' + value % 10);
        value /= 10;
    }
    while (count > 0) {
        count--;
        dst[pos++] = reversed[count];
    }
    dst[pos] = '\0';
}

static uint8_t port_inb(uint16_t port)
{
    uint8_t value = 0;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void port_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" :: "a"(value), "Nd"(port));
}

static void ps2_wait_write(void)
{
    int guard = 100000;
    while ((port_inb(0x64) & 2) != 0 && guard-- > 0) {
    }
}

static void ps2_flush(void)
{
    int guard = 100000;
    while ((port_inb(0x64) & 1) != 0 && guard-- > 0) {
        (void)port_inb(0x60);
    }
}

static uint8_t ps2_read_data(void)
{
    int guard = 100000;
    while ((port_inb(0x64) & 1) == 0 && guard-- > 0) {
    }
    return port_inb(0x60);
}

static void ps2_mouse_command(uint8_t command)
{
    ps2_wait_write();
    port_outb(0x64, 0xD4);
    ps2_wait_write();
    port_outb(0x60, command);
    (void)ps2_read_data();
}

static void ps2_mouse_init(void)
{
    ps2_flush();
    ps2_wait_write();
    port_outb(0x64, 0xA8);
    ps2_wait_write();
    port_outb(0x64, 0x20);
    uint8_t config = ps2_read_data();
    config = (uint8_t)(config | 2U);
    ps2_wait_write();
    port_outb(0x64, 0x60);
    ps2_wait_write();
    port_outb(0x60, config);
    ps2_mouse_command(0xF6);
    ps2_mouse_command(0xFF);
    (void)ps2_read_data();
    (void)ps2_read_data();
    ps2_mouse_command(0xF4);
    ps2_flush();
}

static uint8_t ps2_packet[3];
static int ps2_packet_index = 0;
static int ps2_left_state = 0;
static int ps2_right_state = 0;
static int ps2_middle_state = 0;

static void ps2_poll_mouse(void)
{
    mouse_left_pressed = 0;
    mouse_left_released = 0;
    mouse_right_pressed = 0;
    mouse_right_released = 0;
    mouse_middle_pressed = 0;
    mouse_middle_released = 0;
    int guard = 256;
    while ((port_inb(0x64) & 1) != 0 && guard-- > 0) {
        uint8_t byte = port_inb(0x60);
        if (ps2_packet_index == 0 && (byte & 0x08) == 0) {
            continue;
        }
        ps2_packet[ps2_packet_index] = byte;
        ps2_packet_index++;
        if (ps2_packet_index < 3) {
            continue;
        }
        ps2_packet_index = 0;
        int dx = ps2_packet[1];
        if ((ps2_packet[0] & 0x10) != 0) {
            dx -= 256;
        }
        int dy = ps2_packet[2];
        if ((ps2_packet[0] & 0x20) != 0) {
            dy -= 256;
        }
        int next_x = mouse_x + dx;
        int next_y = mouse_y - dy;
        if (next_x < 0) {
            next_x = 0;
        }
        if (next_x >= framebuffer_width) {
            next_x = framebuffer_width - 1;
        }
        if (next_y < 0) {
            next_y = 0;
        }
        if (next_y >= framebuffer_height) {
            next_y = framebuffer_height - 1;
        }
        mouse_x = next_x;
        mouse_y = next_y;
        int left = (ps2_packet[0] & 1) != 0 ? 1 : 0;
        int right = (ps2_packet[0] & 2) != 0 ? 1 : 0;
        int middle = (ps2_packet[0] & 4) != 0 ? 1 : 0;
        mouse_left_pressed = left && !ps2_left_state ? 1 : 0;
        mouse_left_released = !left && ps2_left_state ? 1 : 0;
        mouse_right_pressed = right && !ps2_right_state ? 1 : 0;
        mouse_right_released = !right && ps2_right_state ? 1 : 0;
        mouse_middle_pressed = middle && !ps2_middle_state ? 1 : 0;
        mouse_middle_released = !middle && ps2_middle_state ? 1 : 0;
        ps2_left_state = left;
        ps2_right_state = right;
        ps2_middle_state = middle;
    }
    mouse_left_down = ps2_left_state;
    mouse_right_down = ps2_right_state;
    mouse_middle_down = ps2_middle_state;
}

extern "C" void kernel_main(uint32_t *multiboot_info)
{
    uint32_t flags = multiboot_info[0];
    if ((flags & (1U << 12)) != 0U) {
        uint64_t address = (uint64_t)multiboot_info[22] | ((uint64_t)multiboot_info[23] << 32);
        framebuffer = (uint32_t *)(uintptr_t)address;
        framebuffer_pitch = (int)multiboot_info[24];
        framebuffer_width = (int)multiboot_info[25];
        framebuffer_height = (int)multiboot_info[26];
    }
    if (framebuffer == 0) {
        bochs_setup_framebuffer();
    }
    if (framebuffer_pitch <= 0) {
        framebuffer_pitch = framebuffer_width * 4;
    }

    wx_init_config_t config;
    config.width = framebuffer_width;
    config.height = framebuffer_height;
    config.alloc = kernel_alloc;
    config.free_fn = kernel_free;
    config.read_file = kernel_read_file;
    config.flush = kernel_flush;
    if (wx_init(&config) != WX_OK) {
        for (;;) {
        }
    }

    wx_new_rectangle("background", 0, 0, framebuffer_width, framebuffer_height, 0, 0x0A0D20FFU);
    wx_edit_rectangle("background", "gradient", 90.0, (uint32_t)0x0A0D20FFU, (uint32_t)0x261236FFU);
    wx_new_circle("glow_big", 820, 520, 300, 300, 1, 0x7C5CFFFFU);
    wx_edit_circle("glow_big", "opacity", 46);
    wx_new_circle("glow_small", -40, -40, 220, 220, 1, 0x38BDF8FFU);
    wx_edit_circle("glow_small", "opacity", 38);
    wx_new_text("clock", 876, 30, 2, "arial.ttf", 15, 0x94A3B8FFU, "60 FPS");
    wx_new_container("main_window", 202, 120, 620, 400, 2, 0x17172EFFU);
    wx_edit_container("main_window", "borderradius", 24, 24, 24, 24);
    wx_edit_container("main_window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_edit_container("main_window", "overflow", WX_OVERFLOW_HIDDEN);
    wx_new_rectangle("main_topbar", 20, 20, 580, 46, 3, 0x23234AFFU);
    wx_edit_rectangle("main_topbar", "parent", "main_window");
    wx_edit_rectangle("main_topbar", "borderradius", 23, 23, 23, 23);
    wx_new_circle("btn_close", 18, 15, 15, 15, 4, 0xFF5F57FFU);
    wx_edit_circle("btn_close", "parent", "main_topbar");
    wx_new_circle("btn_minimize", 42, 15, 15, 15, 4, 0xFEBC2EFFU);
    wx_edit_circle("btn_minimize", "parent", "main_topbar");
    wx_new_circle("btn_maximize", 66, 15, 15, 15, 4, 0x28C840FFU);
    wx_edit_circle("btn_maximize", "parent", "main_topbar");
    wx_new_text("main_title", 94, 14, 4, "arial.ttf", 17, 0xF5F5F5FFU, "WINIX TERMINAL");
    wx_edit_text("main_title", "parent", "main_topbar");
    wx_new_text("main_version", 520, 20, 4, "arial.ttf", 12, 0x8E93B8FFU, "v0.4");
    wx_edit_text("main_version", "parent", "main_topbar");
    wx_new_rectangle("sidebar", 20, 86, 150, 294, 3, 0x12122BFFU);
    wx_edit_rectangle("sidebar", "parent", "main_window");
    wx_edit_rectangle("sidebar", "borderradius", 18, 18, 18, 18);
    const char *nav_labels[3] = {"HOME", "FILES", "CODE"};
    for (int i = 0; i < 3; i++) {
        char bg_name[16];
        char dot_name[16];
        char text_name[16];
        make_indexed_name(bg_name, "nav_bg", i);
        make_indexed_name(dot_name, "nav_dot", i);
        make_indexed_name(text_name, "nav_text", i);
        int y = 20 + i * 46;
        bool selected = i == 0;
        wx_new_rectangle(bg_name, 14, y, 122, 34, 3, selected ? 0x2A2A5EFFU : 0x1B1B38FFU);
        wx_edit_rectangle(bg_name, "borderradius", 17, 17, 17, 17);
        wx_edit_rectangle(bg_name, "parent", "sidebar");
        wx_new_circle(dot_name, 12, 11, 12, 12, 4, selected ? 0xF38BA8FFU : 0x5B5F8AFFU);
        wx_edit_circle(dot_name, "parent", bg_name);
        wx_new_text(text_name, 32, 8, 4, "arial.ttf", 13, selected ? 0xF5F5F5FFU : 0x9A9FC4FFU, nav_labels[i]);
        wx_edit_text(text_name, "parent", bg_name);
    }
    wx_new_image("logo", 26, 178, 98, 72, 4, "logo.png");
    wx_edit_image("logo", "parent", "sidebar");
    wx_edit_image("logo", "borderradius", 16, 16, 16, 16);
    wx_new_rectangle("editor", 190, 86, 410, 294, 3, 0x0D0D1CFFU);
    wx_edit_rectangle("editor", "parent", "main_window");
    wx_edit_rectangle("editor", "borderradius", 18, 18, 18, 18);
    wx_edit_rectangle("editor", "gradient", 45.0, (uint32_t)0x23235EFFU, (uint32_t)0x0D0D1CFFU);
    const int line_widths[8] = {180, 260, 120, 300, 210, 150, 330, 190};
    const uint32_t line_colors[8] = {0x89B4FAFFU, 0xF38BA8FFU, 0xA6E3A1FFU, 0xF9E2AFFFU, 0x89B4FAFFU, 0xFAB387FFU, 0xA6E3A1FFU, 0x8E93B8FFU};
    for (int i = 0; i < 8; i++) {
        char name[16];
        make_indexed_name(name, "code_line", i);
        wx_new_rectangle(name, 20, 20 + i * 28, line_widths[i], 10, 4, line_colors[i]);
        wx_edit_rectangle(name, "borderradius", 5, 5, 5, 5);
        wx_edit_rectangle(name, "parent", "editor");
    }
    wx_new_text("editor_status", 48, 256, 4, "arial.ttf", 12, 0x5F6B8AFFU, "READY");
    wx_edit_text("editor_status", "parent", "editor");
    wx_new_rectangle("small_window", 84, 452, 340, 208, 5, 0x1A1A36FFU);
    wx_edit_rectangle("small_window", "borderradius", 20, 20, 20, 20);
    wx_edit_rectangle("small_window", "outline", 2, 120.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_new_rectangle("small_top", 16, 16, 308, 38, 6, 0x25254AFFU);
    wx_edit_rectangle("small_top", "parent", "small_window");
    wx_edit_rectangle("small_top", "borderradius", 19, 19, 19, 19);
    wx_new_text("small_title", 20, 9, 7, "arial.ttf", 17, 0xF5F5F5FFU, "HELLO WINDOW");
    wx_edit_text("small_title", "parent", "small_top");
    wx_new_rectangle("progress_track", 28, 88, 220, 14, 6, 0x0F0F20FFU);
    wx_edit_rectangle("progress_track", "parent", "small_window");
    wx_edit_rectangle("progress_track", "borderradius", 7, 7, 7, 7);
    wx_new_rectangle("progress", 28, 88, 24, 14, 7, 0xA6E3A1FFU);
    wx_edit_rectangle("progress", "parent", "small_window");
    wx_edit_rectangle("progress", "borderradius", 7, 7, 7, 7);
    wx_new_text("small_hint", 28, 120, 7, "arial.ttf", 13, 0x9A9FC4FFU, "RENDERING WITH WINIX");
    wx_edit_text("small_hint", "parent", "small_window");
    wx_new_triangle("small_triangle", 246, 88, 64, 54, 6, 0xF9E2AFFFU);
    wx_edit_triangle("small_triangle", "parent", "small_window");
    wx_new_hexagon("small_hexagon", 246, 148, 58, 48, 6, 0x89B4FAFFU);
    wx_edit_hexagon("small_hexagon", "parent", "small_window");
    wx_new_rectangle("dock", 312, 696, 400, 52, 6, 0x17172EFFU);
    wx_edit_rectangle("dock", "borderradius", 26, 26, 26, 26);
    wx_edit_rectangle("dock", "outline", 1, 0.0, (uint32_t)0xFFFFFF2AU, (uint32_t)0xFFFFFF0AU);
    const uint32_t dock_colors[4] = {0xF38BA8FFU, 0xF9E2AFFFU, 0xA6E3A1FFU, 0x89B4FAFFU};
    for (int i = 0; i < 4; i++) {
        char name[16];
        make_indexed_name(name, "dock_icon", i);
        wx_new_circle(name, 386 + i * 76, 710, 24, 24, 7, dock_colors[i]);
    }

    wx_new_triangle("cursor_shadow", 513, 385, 14, 18, 20, 0x000000FFU);
    wx_new_triangle("cursor", 512, 384, 14, 18, 21, 0xF5F5F5FFU);
    mouse_x = 512;
    mouse_y = 384;
    ps2_mouse_init();
    int main_x = 202;
    int main_y = 120;
    int small_x = 84;
    int small_y = 452;
    int dragging = 0;
    int grab_dx = 0;
    int grab_dy = 0;
    int was_left = 0;
    uint32_t frame = 0;
    for (;;) {
        int phase = (int)(frame % 400U);
        int pingpong = phase < 200 ? phase : 400 - phase;
        ps2_poll_mouse();
        int left = mouse_left_down != 0;
        if (left && !was_left) {
            if (mouse_x >= small_x + 16 && mouse_x < small_x + 324 && mouse_y >= small_y + 16 && mouse_y < small_y + 54) {
                dragging = 2;
                grab_dx = mouse_x - small_x;
                grab_dy = mouse_y - small_y;
            } else if (mouse_x >= main_x + 20 && mouse_x < main_x + 600 && mouse_y >= main_y + 20 && mouse_y < main_y + 66) {
                dragging = 1;
                grab_dx = mouse_x - main_x;
                grab_dy = mouse_y - main_y;
            }
        }
        if (left && dragging == 1) {
            int next_x = mouse_x - grab_dx;
            int next_y = mouse_y - grab_dy;
            if (next_x < 0) {
                next_x = 0;
            }
            if (next_x > framebuffer_width - 620) {
                next_x = framebuffer_width - 620;
            }
            if (next_y < 0) {
                next_y = 0;
            }
            if (next_y > framebuffer_height - 400) {
                next_y = framebuffer_height - 400;
            }
            if (next_x != main_x || next_y != main_y) {
                main_x = next_x;
                main_y = next_y;
                wx_edit_container("main_window", "x", main_x);
                wx_edit_container("main_window", "y", main_y);
            }
        } else if (left && dragging == 2) {
            int next_x = mouse_x - grab_dx;
            int next_y = mouse_y - grab_dy;
            if (next_x < 0) {
                next_x = 0;
            }
            if (next_x > framebuffer_width - 340) {
                next_x = framebuffer_width - 340;
            }
            if (next_y < 0) {
                next_y = 0;
            }
            if (next_y > framebuffer_height - 208) {
                next_y = framebuffer_height - 208;
            }
            if (next_x != small_x || next_y != small_y) {
                small_x = next_x;
                small_y = next_y;
                wx_edit_rectangle("small_window", "x", small_x);
                wx_edit_rectangle("small_window", "y", small_y);
            }
        }
        if (!left) {
            dragging = 0;
        }
        was_left = left;
        static int last_cursor_x = -1;
        static int last_cursor_y = -1;
        if (mouse_x != last_cursor_x || mouse_y != last_cursor_y) {
            last_cursor_x = mouse_x;
            last_cursor_y = mouse_y;
            wx_edit_triangle("cursor_shadow", "x", mouse_x + 1);
            wx_edit_triangle("cursor_shadow", "y", mouse_y + 1);
            wx_edit_triangle("cursor", "x", mouse_x);
            wx_edit_triangle("cursor", "y", mouse_y);
        }
        wx_edit_rectangle("progress", "width", 20 + pingpong);
        wx_tick(frame * 16U);
        frame++;
    }
}
