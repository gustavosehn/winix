/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../core/wx_core.h"
#include "wx_image_decode.h"

#define WX_STB_HEADER_SIZE 16

static void *wx_stb_alloc(size_t size)
{
    uint8_t *base = (uint8_t *)wx_core_alloc(size + WX_STB_HEADER_SIZE);
    if (base == 0) {
        return 0;
    }
    *(size_t *)base = size;
    return base + WX_STB_HEADER_SIZE;
}

static void wx_stb_free(void *ptr)
{
    if (ptr == 0) {
        return;
    }
    wx_core_free((uint8_t *)ptr - WX_STB_HEADER_SIZE);
}

static void *wx_stb_realloc(void *ptr, size_t size)
{
    if (ptr == 0) {
        return wx_stb_alloc(size);
    }
    if (size == 0) {
        wx_stb_free(ptr);
        return 0;
    }
    size_t old_size = *(size_t *)((uint8_t *)ptr - WX_STB_HEADER_SIZE);
    void *next = wx_stb_alloc(size);
    if (next == 0) {
        return 0;
    }
    size_t count = old_size < size ? old_size : size;
    uint8_t *dst = (uint8_t *)next;
    uint8_t *src = (uint8_t *)ptr;
    for (size_t i = 0; i < count; i++) {
        dst[i] = src[i];
    }
    wx_stb_free(ptr);
    return next;
}

#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#define STBI_MALLOC(size) wx_stb_alloc(size)
#define STBI_REALLOC(ptr, size) wx_stb_realloc(ptr, size)
#define STBI_FREE(ptr) wx_stb_free(ptr)
#define STBI_ASSERT(x) ((void)0)
#include "stb_image.h"

#define malloc wx_stb_alloc
#define free wx_stb_free
#define realloc wx_stb_realloc
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg.h"
#include "nanosvgrast.h"
#undef malloc
#undef free
#undef realloc

static bool wx_path_is_svg(const char *path)
{
    if (path == 0) {
        return false;
    }
    int length = 0;
    while (path[length] != '\0') {
        length++;
    }
    if (length < 4) {
        return false;
    }
    const char *suffix = path + length - 4;
    char lower[4];
    for (int i = 0; i < 4; i++) {
        char c = suffix[i];
        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        lower[i] = c;
    }
    return lower[0] == '.' && lower[1] == 's' && lower[2] == 'v' && lower[3] == 'g';
}

static uint32_t *wx_convert_rgba(const unsigned char *rgba, int width, int height)
{
    size_t count = (size_t)width * (size_t)height;
    uint32_t *pixels = (uint32_t *)wx_stb_alloc(count * sizeof(uint32_t));
    if (pixels == 0) {
        return 0;
    }
    for (size_t i = 0; i < count; i++) {
        uint32_t red = rgba[i * 4];
        uint32_t green = rgba[i * 4 + 1];
        uint32_t blue = rgba[i * 4 + 2];
        uint32_t alpha = rgba[i * 4 + 3];
        pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
    }
    return pixels;
}

static bool wx_decode_svg(const void *data, size_t size, wx_decoded_image *out)
{
    char *text = (char *)wx_stb_alloc(size + 1);
    if (text == 0) {
        return false;
    }
    const unsigned char *bytes = (const unsigned char *)data;
    for (size_t i = 0; i < size; i++) {
        text[i] = (char)bytes[i];
    }
    text[size] = '\0';
    NSVGimage *image = nsvgParse(text, "px", 96.0f);
    wx_stb_free(text);
    if (image == 0) {
        return false;
    }
    int width = (int)(image->width + 0.5f);
    int height = (int)(image->height + 0.5f);
    if (width <= 0 || height <= 0) {
        nsvgDelete(image);
        return false;
    }
    unsigned char *rgba = (unsigned char *)wx_stb_alloc((size_t)width * (size_t)height * 4U);
    if (rgba == 0) {
        nsvgDelete(image);
        return false;
    }
    NSVGrasterizer *rasterizer = nsvgCreateRasterizer();
    if (rasterizer == 0) {
        wx_stb_free(rgba);
        nsvgDelete(image);
        return false;
    }
    nsvgRasterize(rasterizer, image, 0.0f, 0.0f, 1.0f, rgba, width, height, width * 4);
    nsvgDeleteRasterizer(rasterizer);
    nsvgDelete(image);
    uint32_t *pixels = wx_convert_rgba(rgba, width, height);
    wx_stb_free(rgba);
    if (pixels == 0) {
        return false;
    }
    out->pixels = pixels;
    out->width = width;
    out->height = height;
    return true;
}

bool wx_image_decode(const void *data, size_t size, const char *path, wx_decoded_image *out)
{
    if (data == 0 || size == 0 || out == 0) {
        return false;
    }
    out->pixels = 0;
    out->width = 0;
    out->height = 0;
    if (wx_path_is_svg(path)) {
        return wx_decode_svg(data, size, out);
    }
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char *rgba = stbi_load_from_memory((const unsigned char *)data, (int)size, &width, &height, &channels, 4);
    if (rgba == 0 || width <= 0 || height <= 0) {
        return false;
    }
    uint32_t *pixels = wx_convert_rgba(rgba, width, height);
    stbi_image_free(rgba);
    if (pixels == 0) {
        return false;
    }
    out->pixels = pixels;
    out->width = width;
    out->height = height;
    return true;
}

void wx_image_decode_free_pixels(uint32_t *pixels)
{
    wx_stb_free(pixels);
}
