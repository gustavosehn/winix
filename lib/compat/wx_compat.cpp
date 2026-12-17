/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifdef WINIX_USE_COMPAT_STUBS
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "string.h"
#include "stdlib.h"
#include "math.h"
#include "stdio.h"

extern "C" {

__attribute__((weak)) void *memcpy(void *dst, const void *src, size_t count)
{
    volatile unsigned char *d = (volatile unsigned char *)dst;
    const volatile unsigned char *s = (const volatile unsigned char *)src;
    for (size_t i = 0; i < count; i++) {
        d[i] = s[i];
    }
    return dst;
}

__attribute__((weak)) void *memmove(void *dst, const void *src, size_t count)
{
    volatile unsigned char *d = (volatile unsigned char *)dst;
    const volatile unsigned char *s = (const volatile unsigned char *)src;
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
    volatile unsigned char *d = (volatile unsigned char *)dst;
    for (size_t i = 0; i < count; i++) {
        d[i] = (unsigned char)value;
    }
    return dst;
}

__attribute__((weak)) int memcmp(const void *a, const void *b, size_t count)
{
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;
    for (size_t i = 0; i < count; i++) {
        if (x[i] != y[i]) {
            return (int)x[i] - (int)y[i];
        }
    }
    return 0;
}

__attribute__((weak)) size_t strlen(const char *text)
{
    size_t length = 0;
    while (text[length] != '\0') {
        length++;
    }
    return length;
}

__attribute__((weak)) int strcmp(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

__attribute__((weak)) int strncmp(const char *a, const char *b, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (a[i] != b[i] || a[i] == '\0') {
            return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
        }
    }
    return 0;
}

__attribute__((weak)) char *strcpy(char *dst, const char *src)
{
    int i = 0;
    while (src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
    return dst;
}

__attribute__((weak)) char *strncpy(char *dst, const char *src, size_t count)
{
    size_t i = 0;
    while (i < count && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    while (i < count) {
        dst[i] = '\0';
        i++;
    }
    return dst;
}

__attribute__((weak)) char *strcat(char *dst, const char *src)
{
    int at = 0;
    while (dst[at] != '\0') {
        at++;
    }
    int i = 0;
    while (src[i] != '\0') {
        dst[at + i] = src[i];
        i++;
    }
    dst[at + i] = '\0';
    return dst;
}

__attribute__((weak)) char *strchr(const char *text, int character)
{
    int i = 0;
    while (text[i] != '\0') {
        if (text[i] == (char)character) {
            return (char *)(text + i);
        }
        i++;
    }
    return character == 0 ? (char *)(text + i) : 0;
}

__attribute__((weak)) char *strrchr(const char *text, int character)
{
    int length = 0;
    while (text[length] != '\0') {
        length++;
    }
    for (int i = length; i >= 0; i--) {
        if (text[i] == (char)character) {
            return (char *)(text + i);
        }
    }
    return 0;
}

__attribute__((weak)) char *strstr(const char *text, const char *sub)
{
    int sub_length = 0;
    while (sub[sub_length] != '\0') {
        sub_length++;
    }
    if (sub_length == 0) {
        return (char *)text;
    }
    int length = 0;
    while (text[length] != '\0') {
        length++;
    }
    for (int i = 0; i + sub_length <= length; i++) {
        int j = 0;
        while (j < sub_length && text[i + j] == sub[j]) {
            j++;
        }
        if (j == sub_length) {
            return (char *)(text + i);
        }
    }
    return 0;
}

__attribute__((weak)) int abs(int value)
{
    return value < 0 ? -value : value;
}

__attribute__((weak)) long labs(long value)
{
    return value < 0 ? -value : value;
}

__attribute__((weak)) void abort(void)
{
    for (;;) {
    }
}

__attribute__((weak)) void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))
{
    unsigned char *data = (unsigned char *)base;
    for (size_t i = 1; i < count; i++) {
        size_t j = i;
        while (j > 0 && compare(data + (j - 1) * size, data + j * size) > 0) {
            for (size_t k = 0; k < size; k++) {
                unsigned char temp = data[(j - 1) * size + k];
                data[(j - 1) * size + k] = data[j * size + k];
                data[j * size + k] = temp;
            }
            j--;
        }
    }
}

static unsigned char wx_arena_pool[4 * 1024 * 1024];
static int wx_arena_ready = 0;

struct wx_arena_block {
    uint32_t size;
    uint32_t used;
};

static void wx_arena_init(void)
{
    if (wx_arena_ready) {
        return;
    }
    wx_arena_block *block = (wx_arena_block *)wx_arena_pool;
    block->size = (uint32_t)(sizeof(wx_arena_pool) - sizeof(wx_arena_block));
    block->used = 0;
    wx_arena_ready = 1;
}

__attribute__((weak)) void *malloc(size_t size)
{
    wx_arena_init();
    size = (size + 15U) & ~(size_t)15U;
    unsigned char *cursor = wx_arena_pool;
    unsigned char *end = wx_arena_pool + sizeof(wx_arena_pool);
    while (cursor < end) {
        wx_arena_block *block = (wx_arena_block *)cursor;
        size_t total = sizeof(wx_arena_block) + block->size;
        if (total == 0) {
            break;
        }
        if (!block->used && block->size >= size) {
            if (block->size >= size + sizeof(wx_arena_block) + 16U) {
                wx_arena_block *rest = (wx_arena_block *)(cursor + sizeof(wx_arena_block) + size);
                rest->size = (uint32_t)(block->size - size - sizeof(wx_arena_block));
                rest->used = 0;
                block->size = (uint32_t)size;
            }
            block->used = 1;
            return cursor + sizeof(wx_arena_block);
        }
        cursor += total;
    }
    return 0;
}

__attribute__((weak)) void free(void *ptr)
{
    if (ptr == 0) {
        return;
    }
    unsigned char *address = (unsigned char *)ptr;
    if (address < wx_arena_pool || address >= wx_arena_pool + sizeof(wx_arena_pool)) {
        return;
    }
    wx_arena_block *block = (wx_arena_block *)(address - sizeof(wx_arena_block));
    block->used = 0;
}

__attribute__((weak)) void *realloc(void *ptr, size_t size)
{
    if (ptr == 0) {
        return malloc(size);
    }
    if (size == 0) {
        free(ptr);
        return 0;
    }
    unsigned char *address = (unsigned char *)ptr;
    if (address < wx_arena_pool || address >= wx_arena_pool + sizeof(wx_arena_pool)) {
        return 0;
    }
    wx_arena_block *block = (wx_arena_block *)(address - sizeof(wx_arena_block));
    if (block->size >= size) {
        return ptr;
    }
    void *next = malloc(size);
    if (next == 0) {
        return 0;
    }
    size_t copy_size = block->size < size ? block->size : size;
    unsigned char *d = (unsigned char *)next;
    unsigned char *s = (unsigned char *)ptr;
    for (size_t i = 0; i < copy_size; i++) {
        d[i] = s[i];
    }
    free(ptr);
    return next;
}

__attribute__((weak)) double fabs(double value)
{
    return value < 0.0 ? -value : value;
}

__attribute__((weak)) float fabsf(float value)
{
    return value < 0.0f ? -value : value;
}

__attribute__((weak)) double sqrt(double value)
{
    if (!(value > 0.0)) {
        return 0.0;
    }
    union {
        double input;
        uint64_t bits;
    } converter;
    converter.input = value;
    converter.bits = (converter.bits >> 1) + 0x1FF7A3BEA91B9B9BULL;
    double guess = converter.input;
    for (int i = 0; i < 8; i++) {
        guess = 0.5 * (guess + value / guess);
    }
    return guess;
}

__attribute__((weak)) float sqrtf(float value)
{
    return (float)sqrt((double)value);
}

static double wx_compat_sin_poly(double x)
{
    double term = x;
    double sum = x;
    double x2 = x * x;
    for (int n = 1; n <= 10; n++) {
        term *= -x2 / (double)((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

static void wx_compat_reduce_angle(double value, double *out_angle, int *out_quadrant)
{
    double pi = 3.14159265358979323846;
    double turns = (double)(long long)(value / (2.0 * pi));
    double angle = value - turns * 2.0 * pi;
    if (angle > pi) {
        angle -= 2.0 * pi;
    } else if (angle < -pi) {
        angle += 2.0 * pi;
    }
    int quadrant = 0;
    if (angle > pi / 2.0) {
        quadrant = 1;
        angle = pi - angle;
    } else if (angle < -pi / 2.0) {
        quadrant = 2;
        angle = -pi - angle;
    }
    *out_angle = angle;
    *out_quadrant = quadrant;
}

__attribute__((weak)) double sin(double value)
{
    double angle = 0.0;
    int quadrant = 0;
    wx_compat_reduce_angle(value, &angle, &quadrant);
    double result = wx_compat_sin_poly(angle);
    return quadrant == 1 ? result : result;
}

__attribute__((weak)) float sinf(float value)
{
    return (float)sin((double)value);
}

__attribute__((weak)) double cos(double value)
{
    double angle = 0.0;
    int quadrant = 0;
    wx_compat_reduce_angle(value, &angle, &quadrant);
    double term = 1.0;
    double result = 1.0;
    double angle2 = angle * angle;
    for (int n = 1; n <= 10; n++) {
        term *= -angle2 / (double)((2 * n - 1) * (2 * n));
        result += term;
    }
    return quadrant == 0 ? result : -result;
}

__attribute__((weak)) float cosf(float value)
{
    return (float)cos((double)value);
}

__attribute__((weak)) double tan(double value)
{
    double cosine = cos(value);
    if (cosine == 0.0) {
        return 1e30;
    }
    return sin(value) / cosine;
}

__attribute__((weak)) float tanf(float value)
{
    return (float)tan((double)value);
}

static double wx_compat_atan_poly(double value)
{
    double term = value;
    double sum = value;
    double x2 = value * value;
    for (int n = 1; n <= 16; n++) {
        term *= -x2;
        sum += term / (double)(2 * n + 1);
    }
    return sum;
}

static double wx_compat_atan(double value)
{
    double pi = 3.14159265358979323846;
    if (value < 0.0) {
        return -wx_compat_atan(-value);
    }
    if (value > 1.0) {
        return pi / 2.0 - wx_compat_atan_poly(1.0 / value);
    }
    return wx_compat_atan_poly(value);
}

__attribute__((weak)) double atan2(double y, double x)
{
    double pi = 3.14159265358979323846;
    if (x > 0.0) {
        return wx_compat_atan(y / x);
    }
    if (x < 0.0) {
        double base = wx_compat_atan(y / x);
        return y >= 0.0 ? base + pi : base - pi;
    }
    if (y > 0.0) {
        return pi / 2.0;
    }
    if (y < 0.0) {
        return -pi / 2.0;
    }
    return 0.0;
}

__attribute__((weak)) float atan2f(float y, float x)
{
    return (float)atan2((double)y, (double)x);
}

__attribute__((weak)) double exp(double value)
{
    double ln2 = 0.69314718055994530942;
    int steps = (int)(value / ln2 + (value >= 0.0 ? 0.5 : -0.5));
    double reduced = value - (double)steps * ln2;
    double term = 1.0;
    double sum = 1.0;
    for (int n = 1; n <= 14; n++) {
        term *= reduced / (double)n;
        sum += term;
    }
    if (steps >= 0) {
        for (int i = 0; i < steps; i++) {
            sum *= 2.0;
        }
    } else {
        for (int i = 0; i < -steps; i++) {
            sum *= 0.5;
        }
    }
    return sum;
}

__attribute__((weak)) float expf(float value)
{
    return (float)exp((double)value);
}

__attribute__((weak)) double log(double value)
{
    if (!(value > 0.0)) {
        return 0.0;
    }
    union {
        double input;
        uint64_t bits;
    } converter;
    converter.input = value;
    int exponent = (int)((converter.bits >> 52) & 0x7FFU) - 1023;
    converter.bits = (converter.bits & 0x800FFFFFFFFFFFFFULL) | (1023ULL << 52);
    double mantissa = converter.input;
    double shifted = (mantissa - 1.0) / (mantissa + 1.0);
    double shifted2 = shifted * shifted;
    double term = shifted;
    double sum = shifted;
    for (int n = 1; n <= 16; n++) {
        term *= shifted2;
        sum += term / (double)(2 * n + 1);
    }
    return (double)exponent * 0.69314718055994530942 + 2.0 * sum;
}

__attribute__((weak)) float logf(float value)
{
    return (float)log((double)value);
}

__attribute__((weak)) double pow(double base, double exponent)
{
    if (base == 0.0) {
        return 0.0;
    }
    if (base < 0.0) {
        return 0.0;
    }
    return exp(exponent * log(base));
}

__attribute__((weak)) float powf(float base, float exponent)
{
    return (float)pow((double)base, (double)exponent);
}

__attribute__((weak)) double floor(double value)
{
    double truncated = (double)(long long)value;
    return value < truncated ? truncated - 1.0 : truncated;
}

__attribute__((weak)) float floorf(float value)
{
    return (float)floor((double)value);
}

__attribute__((weak)) double ceil(double value)
{
    double truncated = (double)(long long)value;
    return value > truncated ? truncated + 1.0 : truncated;
}

__attribute__((weak)) float ceilf(float value)
{
    return (float)ceil((double)value);
}

__attribute__((weak)) double fmod(double x, double y)
{
    if (y == 0.0) {
        return x;
    }
    double quotient = (double)(long long)(x / y);
    return x - quotient * y;
}

__attribute__((weak)) float fmodf(float x, float y)
{
    return (float)fmod((double)x, (double)y);
}

__attribute__((weak)) FILE *fopen(const char *, const char *)
{
    return 0;
}

__attribute__((weak)) int fclose(FILE *)
{
    return -1;
}

__attribute__((weak)) size_t fread(void *, size_t, size_t, FILE *)
{
    return 0;
}

__attribute__((weak)) size_t fwrite(const void *, size_t, size_t, FILE *)
{
    return 0;
}

__attribute__((weak)) int fseek(FILE *, long, int)
{
    return -1;
}

__attribute__((weak)) long ftell(FILE *)
{
    return -1;
}

__attribute__((weak)) void rewind(FILE *)
{
}

__attribute__((weak)) int fgetc(FILE *)
{
    return -1;
}

__attribute__((weak)) int fputc(int, FILE *)
{
    return -1;
}

__attribute__((weak)) int feof(FILE *)
{
    return 1;
}

__attribute__((weak)) int ferror(FILE *)
{
    return 1;
}

__attribute__((weak)) int ungetc(int, FILE *)
{
    return -1;
}

__attribute__((weak)) double ldexp(double value, int exponent)
{
    double factor = exponent >= 0 ? 2.0 : 0.5;
    double scale = factor;
    int remaining = exponent >= 0 ? exponent : -exponent;
    double result = value;
    for (int i = 0; i < remaining; i++) {
        result *= scale;
    }
    return result;
}

__attribute__((weak)) float ldexpf(float value, int exponent)
{
    return (float)ldexp((double)value, exponent);
}

__attribute__((weak)) double round(double value)
{
    return value >= 0.0 ? floor(value + 0.5) : ceil(value - 0.5);
}

__attribute__((weak)) float roundf(float value)
{
    return (float)round((double)value);
}

__attribute__((weak)) double asin(double value)
{
    if (value > 1.0) {
        value = 1.0;
    }
    if (value < -1.0) {
        value = -1.0;
    }
    return atan2(value, sqrt(1.0 - value * value));
}

__attribute__((weak)) float asinf(float value)
{
    return (float)asin((double)value);
}

__attribute__((weak)) double acos(double value)
{
    if (value > 1.0) {
        value = 1.0;
    }
    if (value < -1.0) {
        value = -1.0;
    }
    return atan2(sqrt(1.0 - value * value), value);
}

__attribute__((weak)) float acosf(float value)
{
    return (float)acos((double)value);
}

static unsigned long long wx_compat_parse_unsigned(const char *text, char **end, int base, int *negative)
{
    const char *cursor = text;
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
        cursor++;
    }
    *negative = 0;
    if (*cursor == '+' || *cursor == '-') {
        *negative = *cursor == '-';
        cursor++;
    }
    if (base == 0) {
        if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
            base = 16;
        } else if (cursor[0] == '0') {
            base = 8;
        } else {
            base = 10;
        }
    }
    if (base == 16 && cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
        cursor += 2;
    }
    unsigned long long value = 0;
    int any = 0;
    while (*cursor != '\0') {
        int digit = -1;
        if (*cursor >= '0' && *cursor <= '9') {
            digit = *cursor - '0';
        } else if (*cursor >= 'a' && *cursor <= 'f') {
            digit = *cursor - 'a' + 10;
        } else if (*cursor >= 'A' && *cursor <= 'F') {
            digit = *cursor - 'A' + 10;
        }
        if (digit < 0 || digit >= base) {
            break;
        }
        value = value * (unsigned long long)base + (unsigned long long)digit;
        any = 1;
        cursor++;
    }
    if (end != 0) {
        *end = (char *)(any ? cursor : text);
    }
    return value;
}

__attribute__((weak)) long long strtoll(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_compat_parse_unsigned(text, end, base, &negative);
    return negative ? -(long long)value : (long long)value;
}

__attribute__((weak)) unsigned long long strtoull(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_compat_parse_unsigned(text, end, base, &negative);
    return negative ? (0ULL - value) : value;
}

__attribute__((weak)) long strtol(const char *text, char **end, int base)
{
    return (long)strtoll(text, end, base);
}

__attribute__((weak)) unsigned long strtoul(const char *text, char **end, int base)
{
    return (unsigned long)strtoull(text, end, base);
}

__attribute__((weak)) int atoi(const char *text)
{
    return (int)strtol(text, 0, 10);
}

__attribute__((weak)) long atol(const char *text)
{
    return strtol(text, 0, 10);
}

__attribute__((weak)) double strtod(const char *text, char **end)
{
    const char *cursor = text;
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
        cursor++;
    }
    int negative = 0;
    if (*cursor == '+' || *cursor == '-') {
        negative = *cursor == '-';
        cursor++;
    }
    double value = 0.0;
    int digits = 0;
    while (*cursor >= '0' && *cursor <= '9') {
        value = value * 10.0 + (double)(*cursor - '0');
        cursor++;
        digits++;
    }
    if (*cursor == '.') {
        cursor++;
        double scale = 0.1;
        while (*cursor >= '0' && *cursor <= '9') {
            value += (double)(*cursor - '0') * scale;
            scale *= 0.1;
            cursor++;
            digits++;
        }
    }
    if (digits == 0) {
        if (end != 0) {
            *end = (char *)text;
        }
        return 0.0;
    }
    if (*cursor == 'e' || *cursor == 'E') {
        const char *exponent_start = cursor + 1;
        int exponent_negative = 0;
        if (*exponent_start == '+' || *exponent_start == '-') {
            exponent_negative = *exponent_start == '-';
            exponent_start++;
        }
        int exponent_value = 0;
        int exponent_digits = 0;
        while (*exponent_start >= '0' && *exponent_start <= '9') {
            exponent_value = exponent_value * 10 + (*exponent_start - '0');
            exponent_start++;
            exponent_digits++;
        }
        if (exponent_digits > 0) {
            double factor = 1.0;
            for (int i = 0; i < exponent_value; i++) {
                factor *= 10.0;
            }
            value = exponent_negative ? value / factor : value * factor;
            cursor = exponent_start;
        }
    }
    if (end != 0) {
        *end = (char *)cursor;
    }
    return negative ? -value : value;
}

__attribute__((weak)) float strtof(const char *text, char **end)
{
    return (float)strtod(text, end);
}

__attribute__((weak)) int sscanf(const char *text, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    const char *cursor = text;
    const char *fmt = format;
    int converted = 0;
    int result = 0;
    while (*fmt != '\0') {
        if (*fmt == ' ' || *fmt == '\t' || *fmt == '\n') {
            while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
                cursor++;
            }
            fmt++;
            continue;
        }
        if (*fmt != '%') {
            if (*cursor == '\0') {
                result = converted == 0 ? EOF : converted;
                goto done;
            }
            if (*cursor != *fmt) {
                break;
            }
            cursor++;
            fmt++;
            continue;
        }
        fmt++;
        if (*fmt == '%') {
            if (*cursor != '%') {
                break;
            }
            cursor++;
            fmt++;
            continue;
        }
        int width = -1;
        if (*fmt >= '0' && *fmt <= '9') {
            width = 0;
            while (*fmt >= '0' && *fmt <= '9') {
                width = width * 10 + (*fmt - '0');
                fmt++;
            }
        }
        if (*fmt != 'c') {
            while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
                cursor++;
            }
        }
        if (*cursor == '\0') {
            result = converted == 0 ? EOF : converted;
            goto done;
        }
        if (*fmt == 'c') {
            char *out = va_arg(args, char *);
            int limit = width > 0 ? width : 1;
            for (int i = 0; i < limit && *cursor != '\0'; i++) {
                out[i] = *cursor++;
            }
            converted++;
        } else if (*fmt == 's') {
            char *out = va_arg(args, char *);
            int written = 0;
            while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n' && (width < 0 || written < width)) {
                out[written++] = *cursor++;
            }
            out[written] = '\0';
            if (written == 0) {
                break;
            }
            converted++;
        } else if (*fmt == 'f' || *fmt == 'e' || *fmt == 'E' || *fmt == 'g' || *fmt == 'G' || *fmt == 'l') {
            int is_long = 0;
            if (*fmt == 'l' && (fmt[1] == 'f' || fmt[1] == 'e' || fmt[1] == 'g')) {
                is_long = 1;
                fmt++;
            }
            char *scan_end = 0;
            double value = strtod(cursor, &scan_end);
            if (scan_end == cursor) {
                break;
            }
            if (width > 0 && (int)(scan_end - cursor) > width) {
                scan_end = (char *)(cursor + width);
            }
            if (is_long) {
                *(va_arg(args, double *)) = value;
            } else {
                *(va_arg(args, float *)) = (float)value;
            }
            cursor = scan_end;
            converted++;
        } else if (*fmt == 'd' || *fmt == 'i') {
            char *scan_end = 0;
            long value = strtol(cursor, &scan_end, 10);
            if (scan_end == cursor) {
                break;
            }
            *(va_arg(args, int *)) = (int)value;
            cursor = scan_end;
            converted++;
        } else if (*fmt == 'u') {
            char *scan_end = 0;
            unsigned long value = strtoul(cursor, &scan_end, 10);
            if (scan_end == cursor) {
                break;
            }
            *(va_arg(args, unsigned int *)) = (unsigned int)value;
            cursor = scan_end;
            converted++;
        } else if (*fmt == 'x' || *fmt == 'X') {
            char *scan_end = 0;
            unsigned long value = strtoul(cursor, &scan_end, 16);
            if (scan_end == cursor) {
                break;
            }
            *(va_arg(args, unsigned int *)) = (unsigned int)value;
            cursor = scan_end;
            converted++;
        } else {
            break;
        }
        fmt++;
    }
    result = converted;
done:
    va_end(args);
    return result;
}

}
#endif
