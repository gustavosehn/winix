/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifdef WINIX_USE_COMPAT_STUBS
#include <stddef.h>
#include <stdint.h>

extern "C" {

__attribute__((weak)) void *memcpy(void *dst, const void *src, size_t count)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    for (size_t i = 0; i < count; i++) {
        d[i] = s[i];
    }
    return dst;
}

__attribute__((weak)) void *memmove(void *dst, const void *src, size_t count)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    if (d < s) {
        for (size_t i = 0; i < count; i++) {
            d[i] = s[i];
        }
    } else {
        for (size_t i = count; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }
    return dst;
}

__attribute__((weak)) void *memset(void *dst, int value, size_t count)
{
    unsigned char *d = (unsigned char *)dst;
    for (size_t i = 0; i < count; i++) {
        d[i] = (unsigned char)value;
    }
    return dst;
}

}
#endif
