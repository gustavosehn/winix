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
    uint8_t *dst_base = (uint8_t *)framebuffer;
    const uint8_t *src_base = (const uint8_t *)pixels;
    for (int row = 0; row < dirty_height; row++) {
        uint8_t *dst = dst_base + (y + row) * framebuffer_pitch + x * 4;
        const uint8_t *src = src_base + (y + row) * stride * 4 + x * 4;
        for (int col = 0; col < dirty_width * 4; col++) {
            dst[col] = src[col];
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

static uint32_t lerp_color(int r1, int g1, int b1, int r2, int g2, int b2, int t)
{
    uint32_t r = (uint32_t)(r1 + (r2 - r1) * t / 255);
    uint32_t g = (uint32_t)(g1 + (g2 - g1) * t / 255);
    uint32_t b = (uint32_t)(b1 + (b2 - b1) * t / 255);
    return (r << 24) | (g << 16) | (b << 8) | 0xFFU;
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

    for (int i = 0; i < 48; i++) {
        char name[16];
        make_indexed_name(name, "band", i);
        uint32_t color = lerp_color(10, 13, 32, 38, 18, 54, i * 255 / 47);
        wx_new_rectangle(name, 0, i * 16, framebuffer_width, 16, 0, color);
    }
    wx_new_circle("glow_big", 820, 520, 300, 300, 1, 0x7C5CFFFFU);
    wx_edit_circle("glow_big", "opacity", 46);
    wx_new_circle("glow_small", -40, -40, 220, 220, 1, 0x38BDF8FFU);
    wx_edit_circle("glow_small", "opacity", 38);
    wx_new_text("clock", 876, 30, 2, "arial.ttf", 15, 0x94A3B8FFU, "60 FPS");
    wx_new_rectangle("main_window", 202, 120, 620, 400, 2, 0x17172EFFU);
    wx_edit_rectangle("main_window", "borderradius", 24, 24, 24, 24);
    wx_edit_rectangle("main_window", "outline", 2, 45.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_new_rectangle("main_topbar", 222, 140, 580, 46, 3, 0x23234AFFU);
    wx_edit_rectangle("main_topbar", "borderradius", 23, 23, 23, 23);
    wx_new_circle("btn_close", 240, 155, 15, 15, 4, 0xFF5F57FFU);
    wx_new_circle("btn_minimize", 264, 155, 15, 15, 4, 0xFEBC2EFFU);
    wx_new_circle("btn_maximize", 288, 155, 15, 15, 4, 0x28C840FFU);
    wx_new_text("main_title", 316, 154, 4, "arial.ttf", 17, 0xF5F5F5FFU, "WINIX TERMINAL");
    wx_new_text("main_version", 742, 160, 4, "arial.ttf", 12, 0x8E93B8FFU, "v0.4");
    wx_new_rectangle("sidebar", 222, 206, 150, 294, 3, 0x12122BFFU);
    wx_edit_rectangle("sidebar", "borderradius", 18, 18, 18, 18);
    const char *nav_labels[3] = {"HOME", "FILES", "CODE"};
    for (int i = 0; i < 3; i++) {
        char bg_name[16];
        char dot_name[16];
        char text_name[16];
        make_indexed_name(bg_name, "nav_bg", i);
        make_indexed_name(dot_name, "nav_dot", i);
        make_indexed_name(text_name, "nav_text", i);
        int y = 226 + i * 46;
        bool selected = i == 0;
        wx_new_rectangle(bg_name, 236, y, 122, 34, 3, selected ? 0x2A2A5EFFU : 0x1B1B38FFU);
        wx_edit_rectangle(bg_name, "borderradius", 17, 17, 17, 17);
        wx_new_circle(dot_name, 248, y + 11, 12, 12, 4, selected ? 0xF38BA8FFU : 0x5B5F8AFFU);
        wx_new_text(text_name, 268, y + 8, 4, "arial.ttf", 13, selected ? 0xF5F5F5FFU : 0x9A9FC4FFU, nav_labels[i]);
    }
    wx_new_image("logo", 248, 384, 98, 72, 4, "logo.png");
    wx_edit_image("logo", "borderradius", 16, 16, 16, 16);
    wx_new_rectangle("editor", 392, 206, 410, 294, 3, 0x0D0D1CFFU);
    wx_edit_rectangle("editor", "borderradius", 18, 18, 18, 18);
    const int line_widths[8] = {180, 260, 120, 300, 210, 150, 330, 190};
    const uint32_t line_colors[8] = {0x89B4FAFFU, 0xF38BA8FFU, 0xA6E3A1FFU, 0xF9E2AFFFU, 0x89B4FAFFU, 0xFAB387FFU, 0xA6E3A1FFU, 0x8E93B8FFU};
    for (int i = 0; i < 8; i++) {
        char name[16];
        make_indexed_name(name, "code_line", i);
        wx_new_rectangle(name, 412, 226 + i * 28, line_widths[i], 10, 4, line_colors[i]);
        wx_edit_rectangle(name, "borderradius", 5, 5, 5, 5);
    }
    wx_new_text("editor_status", 440, 462, 4, "arial.ttf", 12, 0x5F6B8AFFU, "READY");
    wx_new_rectangle("small_window", 84, 452, 340, 208, 5, 0x1A1A36FFU);
    wx_edit_rectangle("small_window", "borderradius", 20, 20, 20, 20);
    wx_edit_rectangle("small_window", "outline", 2, 120.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_new_rectangle("small_top", 100, 468, 308, 38, 6, 0x25254AFFU);
    wx_edit_rectangle("small_top", "borderradius", 19, 19, 19, 19);
    wx_new_text("small_title", 120, 477, 7, "arial.ttf", 17, 0xF5F5F5FFU, "HELLO WINDOW");
    wx_new_rectangle("progress_track", 112, 540, 220, 14, 6, 0x0F0F20FFU);
    wx_edit_rectangle("progress_track", "borderradius", 7, 7, 7, 7);
    wx_new_rectangle("progress", 112, 540, 24, 14, 7, 0xA6E3A1FFU);
    wx_edit_rectangle("progress", "borderradius", 7, 7, 7, 7);
    wx_new_text("small_hint", 112, 572, 7, "arial.ttf", 13, 0x9A9FC4FFU, "RENDERING WITH WINIX");
    wx_new_triangle("small_triangle", 330, 540, 64, 54, 6, 0xF9E2AFFFU);
    wx_new_hexagon("small_hexagon", 330, 600, 58, 48, 6, 0x89B4FAFFU);
    wx_new_rectangle("dock", 312, 696, 400, 52, 6, 0x17172EFFU);
    wx_edit_rectangle("dock", "borderradius", 26, 26, 26, 26);
    wx_edit_rectangle("dock", "outline", 1, 0.0, (uint32_t)0xFFFFFF2AU, (uint32_t)0xFFFFFF0AU);
    const uint32_t dock_colors[4] = {0xF38BA8FFU, 0xF9E2AFFFU, 0xA6E3A1FFU, 0x89B4FAFFU};
    for (int i = 0; i < 4; i++) {
        char name[16];
        make_indexed_name(name, "dock_icon", i);
        wx_new_circle(name, 386 + i * 76, 710, 24, 24, 7, dock_colors[i]);
    }

    uint32_t frame = 0;
    for (;;) {
        int phase = (int)(frame % 400U);
        int pingpong = phase < 200 ? phase : 400 - phase;
        mouse_x = 40 + pingpong;
        mouse_y = 553;
        mouse_left_down = 0;
        wx_edit_rectangle("progress", "width", 20 + pingpong);
        wx_tick(frame * 16U);
        frame++;
    }
}
