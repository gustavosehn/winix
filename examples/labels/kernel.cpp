/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>

#include "wx.h"
#include "globals.h"

static uint32_t *framebuffer = 0;
static int framebuffer_pitch = 0;
static int framebuffer_width = 0;
static int framebuffer_height = 0;
static uint8_t heap_pool[8 * 1024 * 1024];
static size_t heap_top = 0;

static void *kernel_alloc(size_t size)
{
    size = (size + 15U) & ~(size_t)15U;
    if (heap_top + size > sizeof(heap_pool)) {
        return 0;
    }
    void *result = heap_pool + heap_top;
    heap_top += size;
    return result;
}

static void kernel_free(void *ptr)
{
    (void)ptr;
}

extern "C" const unsigned char font_data[];
extern "C" const unsigned char font_data_end[];

#include "logo_png.h"

static int path_equals(const char *path, const char *expected)
{
    int i = 0;
    while (path[i] != '\0' && expected[i] != '\0') {
        if (path[i] != expected[i]) {
            return 0;
        }
        i++;
    }
    return path[i] == expected[i];
}

static void kernel_read_file(const char *path, void **out_data, size_t *out_size)
{
    if (path_equals(path, "arial.ttf")) {
        *out_data = (void *)font_data;
        *out_size = (size_t)(font_data_end - font_data);
    } else if (path_equals(path, "logo.png")) {
        *out_data = (void *)logo_png;
        *out_size = sizeof(logo_png);
    } else {
        *out_data = 0;
        *out_size = 0;
    }
}

static void kernel_flush(const uint32_t *pixels, int width, int height, int stride, int x, int y, int dirty_width, int dirty_height)
{
    (void)width;
    (void)height;
    if (framebuffer == 0) {
        return;
    }
    for (int row = 0; row < dirty_height; row++) {
        uint32_t *dst = (uint32_t *)((uint8_t *)framebuffer + (y + row) * framebuffer_pitch) + x;
        const uint32_t *src = pixels + (y + row) * stride + x;
        for (int col = 0; col < dirty_width; col++) {
            dst[col] = src[col];
        }
    }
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

static int bochs_setup_framebuffer(void)
{
    bochs_outw(0x01CE, 0);
    uint16_t id = bochs_inw(0x01CF);
    if (id != 0xB0C0 && id != 0xB0C1 && id != 0xB0C2 && id != 0xB0C3 && id != 0xB0C4 && id != 0xB0C5) {
        return 0;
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
    return 1;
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

static uint32_t kernel_time_ms(void)
{
    static uint32_t accumulated_ms = 0;
    static uint32_t remainder_cycles = 0;
    static uint32_t previous_count = 0;
    static int initialized = 0;
    port_outb(0x43, 0);
    uint32_t low = port_inb(0x40);
    uint32_t high = port_inb(0x40);
    uint32_t count = low | (high << 8);
    if (!initialized) {
        previous_count = count;
        initialized = 1;
        return 0;
    }
    uint32_t delta = (previous_count - count) & 0xFFFFU;
    previous_count = count;
    remainder_cycles += delta * 1000U;
    while (remainder_cycles >= 1193182U) {
        remainder_cycles -= 1193182U;
        accumulated_ms++;
    }
    return accumulated_ms;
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
    wx_init(&config);

    wx_new_rectangle("background", 0, 0, framebuffer_width, framebuffer_height, 0, 0x10142EFFU);
    wx_edit_rectangle("background", "gradient", 90.0, (uint32_t)0x0A0E24FFU, (uint32_t)0x261236FFU);
    wx_new_circle("blob_cursor", 760, 90, 180, 180, 1, 0xF38BA880U);
    wx_new_circle("blob_cyan", -60, 520, 220, 220, 1, 0x38BDF880U);
    wx_new_container("main_window", 202, 120, 620, 400, 2, 0x23234DFFU);
    wx_edit_container("main_window", "borderradius", 24, 24, 24, 24);
    wx_edit_container("main_window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_edit_container("main_window", "overflow", WX_OVERFLOW_HIDDEN);
    wx_edit_container("main_window", "draggable", 1);
    wx_edit_container("main_window", "drag-hitbox", 20, 20, 580, 46);
    wx_edit_container("main_window", "resizable", 1);
    wx_edit_container("main_window", "min-width", 480);
    wx_edit_container("main_window", "min-height", 300);
    wx_edit_container("main_window", "shadow", 10, 12, 24, 0, (uint32_t)0x000000AAU);
    wx_new_rectangle("main_topbar", 20, 20, 580, 46, 3, 0x2C2C5EFFU);
    wx_edit_rectangle("main_topbar", "borderradius", 23, 23, 23, 23);
    wx_edit_rectangle("main_topbar", "parent", "main_window");
    wx_new_circle("btn_close", 18, 16, 15, 15, 4, 0xFF5F57FFU);
    wx_edit_circle("btn_close", "parent", "main_topbar");
    wx_new_circle("btn_minimize", 42, 16, 15, 15, 4, 0xFEBC2EFFU);
    wx_edit_circle("btn_minimize", "parent", "main_topbar");
    wx_new_circle("btn_maximize", 66, 16, 15, 15, 4, 0x28C840FFU);
    wx_edit_circle("btn_maximize", "parent", "main_topbar");
    wx_new_text("main_title", 94, 14, 4, "arial.ttf", 16, 0xF5F5F5FFU, "WINIX TERMINAL");
    wx_edit_text("main_title", "parent", "main_topbar");
    wx_new_rectangle("sidebar", 20, 86, 170, 300, 3, 0x1B1B40FFU);
    wx_edit_rectangle("sidebar", "borderradius", 20, 20, 20, 20);
    wx_edit_rectangle("sidebar", "parent", "main_window");
    const char *nav_labels[3] = {"HOME", "FILES", "CODE"};
    for (int i = 0; i < 3; i++) {
        char bg_name[16];
        char text_name[16];
        const char *bg_prefix = "nav_bg";
        const char *text_prefix = "nav_text";
        int pos = 0;
        while (bg_prefix[pos] != '\0') {
            bg_name[pos] = bg_prefix[pos];
            pos++;
        }
        bg_name[pos++] = (char)('0' + i);
        bg_name[pos] = '\0';
        pos = 0;
        while (text_prefix[pos] != '\0') {
            text_name[pos] = text_prefix[pos];
            pos++;
        }
        text_name[pos++] = (char)('0' + i);
        text_name[pos] = '\0';
        wx_new_rectangle(bg_name, 12, 16 + i * 40, 146, 32, 4, i == 0 ? 0x34346AFFU : 0x23234DFFU);
        wx_edit_rectangle(bg_name, "borderradius", 16, 16, 16, 16);
        wx_edit_rectangle(bg_name, "parent", "sidebar");
        wx_new_text(text_name, 14, 8, 5, "arial.ttf", 12, 0xF5F5F5FFU, nav_labels[i]);
        wx_edit_text(text_name, "parent", bg_name);
    }
    wx_new_image("logo", 20, 190, 130, 90, 4, "logo.png");
    wx_edit_image("logo", "borderradius", 16, 16, 16, 16);
    wx_edit_image("logo", "parent", "sidebar");
    wx_new_rectangle("content", 210, 86, 390, 300, 3, 0x1B1B40FFU);
    wx_edit_rectangle("content", "borderradius", 20, 20, 20, 20);
    wx_edit_rectangle("content", "parent", "main_window");
    const int line_widths[6] = {180, 260, 120, 300, 210, 150};
    const uint32_t line_colors[6] = {0x89B4FAFFU, 0xF38BA8FFU, 0xA6E3A1FFU, 0xF9E2AFFFU, 0x89B4FAFFU, 0xFAB387FFU};
    for (int i = 0; i < 6; i++) {
        char name[16];
        const char *prefix = "code_line";
        int pos = 0;
        while (prefix[pos] != '\0') {
            name[pos] = prefix[pos];
            pos++;
        }
        name[pos++] = (char)('0' + i);
        name[pos] = '\0';
        wx_new_rectangle(name, 20, 24 + i * 34, line_widths[i], 10, 4, line_colors[i]);
        wx_edit_rectangle(name, "borderradius", 5, 5, 5, 5);
        wx_edit_rectangle(name, "parent", "content");
    }
    wx_new_container("small_window", 84, 452, 340, 208, 5, 0x23234DFFU);
    wx_edit_container("small_window", "borderradius", 24, 24, 24, 24);
    wx_edit_container("small_window", "outline", 2, 120.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_edit_container("small_window", "overflow", WX_OVERFLOW_HIDDEN);
    wx_edit_container("small_window", "draggable", 1);
    wx_edit_container("small_window", "drag-hitbox", 16, 16, 308, 38);
    wx_edit_container("small_window", "resizable", 1);
    wx_edit_container("small_window", "min-width", 260);
    wx_edit_container("small_window", "min-height", 170);
    wx_edit_container("small_window", "gradient", 45.0, (uint32_t)0x23235EFFU, (uint32_t)0x0D0D1CFFU);
    wx_edit_container("small_window", "shadow", 6, 8, 16, 0, (uint32_t)0x00000099U);
    wx_new_rectangle("small_topbar", 16, 16, 308, 38, 6, 0x2C2C5EFFU);
    wx_edit_rectangle("small_topbar", "borderradius", 19, 19, 19, 19);
    wx_edit_rectangle("small_topbar", "parent", "small_window");
    wx_new_text("small_title", 16, 10, 7, "arial.ttf", 14, 0xF5F5F5FFU, "HELLO WINDOW");
    wx_edit_text("small_title", "parent", "small_topbar");
    wx_new_rectangle("progress_track", 28, 88, 220, 12, 6, 0x34346AFFU);
    wx_edit_rectangle("progress_track", "borderradius", 6, 6, 6, 6);
    wx_edit_rectangle("progress_track", "parent", "small_window");
    wx_new_rectangle("progress", 28, 88, 24, 12, 7, 0xA6E3A1FFU);
    wx_edit_rectangle("progress", "borderradius", 6, 6, 6, 6);
    wx_edit_rectangle("progress", "parent", "small_window");
    wx_new_triangle("triangle", 162, 88, 64, 54, 6, 0xF9E2AFFFU);
    wx_edit_triangle("triangle", "parent", "small_window");
    wx_new_hexagon("hexagon", 162, 152, 58, 48, 6, 0x89B4FAFFU);
    wx_edit_hexagon("hexagon", "parent", "small_window");
    wx_new_line("diagonal", 30, 620, 140, 110, 2, 3, 0xF38BA8FFU);
    wx_new_rectangle("dock", 312, 696, 400, 52, 6, 0x23234DFFU);
    wx_edit_rectangle("dock", "borderradius", 26, 26, 26, 26);
    const uint32_t dock_colors[4] = {0xF38BA8FFU, 0xF9E2AFFFU, 0xA6E3A1FFU, 0x89B4FAFFU};
    for (int i = 0; i < 4; i++) {
        char name[16];
        const char *prefix = "dock_icon";
        int pos = 0;
        while (prefix[pos] != '\0') {
            name[pos] = prefix[pos];
            pos++;
        }
        name[pos++] = (char)('0' + i);
        name[pos] = '\0';
        wx_new_circle(name, 386 + i * 76, 710, 24, 24, 7, dock_colors[i]);
    }
    wx_new_triangle("cursor", 506, 378, 14, 18, 21, 0xF5F5F5FFU);
    mouse_x = 512;
    mouse_y = 384;
    ps2_mouse_init();
    int last_cursor_x = -1;
    int last_cursor_y = -1;
    for (;;) {
        uint32_t now_ms = kernel_time_ms();
        ps2_poll_mouse();
        if (mouse_x != last_cursor_x || mouse_y != last_cursor_y) {
            last_cursor_x = mouse_x;
            last_cursor_y = mouse_y;
            wx_edit_triangle("cursor", "x", mouse_x);
            wx_edit_triangle("cursor", "y", mouse_y);
        }
        uint32_t phase = (now_ms / 10U) % 440U;
        int progress_width = phase < 220U ? 20 + (int)phase : 20 + (int)(440U - phase);
        wx_edit_rectangle("progress", "width", progress_width);
        wx_tick(now_ms);
    }
}
