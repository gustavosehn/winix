/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>

#include "../../core/wx_core.h"
#include "wx_image_decode.h"

#define STBI_MALLOC(size) wx_core_alloc(size)
#define STBI_FREE(ptr) wx_core_free(ptr)
#define STBI_REALLOC(ptr, size) wx_core_realloc(ptr, size)
#define STBI_NO_FILESYSTEM
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"

static int wx_image_is_svg(const unsigned char *data, size_t size)
{
    size_t i = 0;
    while (i < size && (data[i] == ' ' || data[i] == '\t' || data[i] == '\n' || data[i] == '\r')) {
        i++;
    }
    return i < size && data[i] == '<';
}

int wx_image_decode(const char *path, uint32_t **out_pixels, int *out_width, int *out_height)
{
    if (path == 0 || out_pixels == 0 || out_width == 0 || out_height == 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    *out_pixels = 0;
    *out_width = 0;
    *out_height = 0;
    const wx_init_config_t *config = wx_core_config();
    if (config == 0 || config->read_file == 0 || config->free_fn == 0) {
        return WX_ERR_UNSUPPORTED;
    }
    void *raw = 0;
    size_t raw_size = 0;
    config->read_file(path, &raw, &raw_size);
    if (raw == 0 || raw_size == 0) {
        return WX_ERR_NOT_FOUND;
    }
    unsigned char *data = (unsigned char *)raw;
    if (wx_image_is_svg(data, raw_size)) {
        char *copy = (char *)wx_core_alloc(raw_size + 1U);
        if (copy == 0) {
            config->free_fn(raw);
            return WX_ERR_INVALID_ARGUMENT;
        }
        for (size_t i = 0; i < raw_size; i++) {
            copy[i] = (char)data[i];
        }
        copy[raw_size] = '\0';
        config->free_fn(raw);
        NSVGimage *image = nsvgParse(copy, "px", 72.0f);
        wx_core_free(copy);
        if (image == 0) {
            return WX_ERR_INVALID_ARGUMENT;
        }
        int width = (int)(image->width + 0.5f);
        int height = (int)(image->height + 0.5f);
        if (width <= 0 || height <= 0 || width > 4096 || height > 4096) {
            nsvgDelete(image);
            return WX_ERR_INVALID_ARGUMENT;
        }
        NSVGrasterizer *rasterizer = nsvgCreateRasterizer();
        if (rasterizer == 0) {
            nsvgDelete(image);
            return WX_ERR_INVALID_ARGUMENT;
        }
        unsigned char *buffer = (unsigned char *)wx_core_alloc((size_t)width * (size_t)height * 4U);
        if (buffer == 0) {
            nsvgDeleteRasterizer(rasterizer);
            nsvgDelete(image);
            return WX_ERR_INVALID_ARGUMENT;
        }
        nsvgRasterize(rasterizer, image, 0.0f, 0.0f, 1.0f, buffer, width, height, width * 4);
        nsvgDeleteRasterizer(rasterizer);
        nsvgDelete(image);
        uint32_t *pixels = (uint32_t *)buffer;
        int count = width * height;
        for (int i = 0; i < count; i++) {
            uint32_t red = buffer[(size_t)i * 4U];
            uint32_t green = buffer[(size_t)i * 4U + 1U];
            uint32_t blue = buffer[(size_t)i * 4U + 2U];
            uint32_t alpha = buffer[(size_t)i * 4U + 3U];
            pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
        }
        *out_pixels = pixels;
        *out_width = width;
        *out_height = height;
        return WX_OK;
    }
    int width = 0;
    int height = 0;
    int components = 0;
    unsigned char *decoded = stbi_load_from_memory(data, (int)raw_size, &width, &height, &components, 4);
    config->free_fn(raw);
    if (decoded == 0 || width <= 0 || height <= 0) {
        return WX_ERR_INVALID_ARGUMENT;
    }
    uint32_t *pixels = (uint32_t *)wx_core_alloc((size_t)width * (size_t)height * sizeof(uint32_t));
    if (pixels == 0) {
        wx_core_free(decoded);
        return WX_ERR_INVALID_ARGUMENT;
    }
    int count = width * height;
    for (int i = 0; i < count; i++) {
        uint32_t red = decoded[(size_t)i * 4U];
        uint32_t green = decoded[(size_t)i * 4U + 1U];
        uint32_t blue = decoded[(size_t)i * 4U + 2U];
        uint32_t alpha = decoded[(size_t)i * 4U + 3U];
        pixels[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
    }
    wx_core_free(decoded);
    *out_pixels = pixels;
    *out_width = width;
    *out_height = height;
    return WX_OK;
}
