/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>
#include "wx.h"
#include "globals.h"

static uint8_t heap_pool[16 * 1024 * 1024];
static size_t heap_offset = 0;
static uint32_t *framebuffer = 0;
static int framebuffer_pitch = 0;
static int framebuffer_width = 1024;
static int framebuffer_height = 768;

static void *kernel_alloc(size_t size)
{
    size_t aligned = (heap_offset + 15U) & ~(size_t)15U;
    if (aligned + size > sizeof(heap_pool)) {
        return 0;
    }
    heap_offset = aligned + size;
    return &heap_pool[aligned];
}

static void kernel_free(void *ptr)
{
    (void)ptr;
}

static void kernel_read_file(const char *path, void **out_data, size_t *out_size)
{
    (void)path;
    *out_data = 0;
    *out_size = 0;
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

    wx_new_rectangle("background", 0, 0, framebuffer_width, framebuffer_height, 0, 0x181825FFU);
    wx_new_rectangle("window_one", 40, 40, 360, 240, 1, 0x1E1E2EFFU);
    wx_new_rectangle("window_one_topbar", 40, 40, 360, 32, 2, 0x11111BFFU);
    wx_new_rectangle("window_two", 460, 90, 320, 200, 1, 0x313244FFU);
    wx_new_rectangle("window_two_topbar", 460, 90, 320, 32, 2, 0x1E1E2EFFU);
    wx_new_circle("window_two_circle", 480, 140, 90, 90, 2, 0xF38BA8FFU);
    wx_new_triangle("window_two_triangle", 600, 140, 140, 110, 2, 0xA6E3A1FFU);
    wx_new_hexagon("window_two_hexagon", 650, 270, 110, 90, 2, 0x89B4FAFFU);
    wx_new_rectangle("slider", 40, 320, 120, 24, 3, 0xF9E2AFFFU);
    wx_new_line("slider_line", 40, 380, 700, 60, 3, 4, 0xFAB387FFU);
    wx_new_circle("sun", 880, 40, 110, 110, 3, 0xF9E2AFFFU);
    wx_edit_rectangle("window_one", "borderradius", 18, 18, 18, 18);
    wx_edit_rectangle("window_one_topbar", "borderradius", 18, 18, 0, 0);
    wx_edit_rectangle("window_two", "borderradius", 14, 14, 14, 14);
    wx_edit_rectangle("window_two_topbar", "borderradius", 14, 14, 0, 0);
    wx_edit_rectangle("window_two", "outline", 3, 45.0, (uint32_t)0xF38BA8FFU, (uint32_t)0x89B4FAFFU);
    wx_edit_rectangle("window_two", "outline-offset", 2);
    wx_edit_rectangle("slider", "opacity", 170);

    uint32_t frame = 0;
    for (;;) {
        int phase = (int)(frame % 400U);
        int pingpong = phase < 200 ? phase : 400 - phase;
        mouse_x = 40 + pingpong;
        mouse_y = 332;
        mouse_left_down = 0;
        wx_edit_rectangle("slider", "x", 40 + pingpong);
        wx_tick(frame * 16U);
        frame++;
    }
}
