/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifdef WINIX_USE_COMPAT_STUBS
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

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
        unsigned char x = (unsigned char)a[i];
        unsigned char y = (unsigned char)b[i];
        if (x != y || x == 0) {
            return (int)x - (int)y;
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
    if (character == 0) {
        return (char *)(text + i);
    }
    return 0;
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
    if (sub[0] == '\0') {
        return (char *)text;
    }
    int length = 0;
    while (text[length] != '\0') {
        length++;
    }
    int sub_length = 0;
    while (sub[sub_length] != '\0') {
        sub_length++;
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

__attribute__((weak)) void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))
{
    unsigned char *data = (unsigned char *)base;
    for (size_t i = 1; i < count; i++) {
        size_t j = i;
        while (j > 0 && compare(data + (j - 1) * size, data + j * size) > 0) {
            unsigned char *a = data + (j - 1) * size;
            unsigned char *b = data + j * size;
            for (size_t k = 0; k < size; k++) {
                unsigned char temp = a[k];
                a[k] = b[k];
                b[k] = temp;
            }
            j--;
        }
    }
}

static unsigned long long wx_parse_unsigned(const char *text, char **end, int base, int *negative)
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
        } else if (*cursor >= 'a' && *cursor <= 'z') {
            digit = *cursor - 'a' + 10;
        } else if (*cursor >= 'A' && *cursor <= 'Z') {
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

__attribute__((weak)) long strtol(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_parse_unsigned(text, end, base, &negative);
    return negative ? -(long)value : (long)value;
}

__attribute__((weak)) unsigned long strtoul(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_parse_unsigned(text, end, base, &negative);
    return negative ? (unsigned long)(0ULL - value) : (unsigned long)value;
}

__attribute__((weak)) long long strtoll(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_parse_unsigned(text, end, base, &negative);
    return negative ? -(long long)value : (long long)value;
}

__attribute__((weak)) unsigned long long strtoull(const char *text, char **end, int base)
{
    int negative = 0;
    unsigned long long value = wx_parse_unsigned(text, end, base, &negative);
    return negative ? (0ULL - value) : value;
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
    int any = 0;
    while (*cursor >= '0' && *cursor <= '9') {
        value = value * 10.0 + (double)(*cursor - '0');
        any = 1;
        cursor++;
    }
    if (*cursor == '.') {
        cursor++;
        double scale = 0.1;
        while (*cursor >= '0' && *cursor <= '9') {
            value += (*cursor - '0') * scale;
            scale *= 0.1;
            any = 1;
            cursor++;
        }
    }
    if ((*cursor == 'e' || *cursor == 'E') && any) {
        const char *exponent_start = cursor + 1;
        int exponent_negative = 0;
        if (*exponent_start == '+' || *exponent_start == '-') {
            exponent_negative = *exponent_start == '-';
            exponent_start++;
        }
        int digits = 0;
        int exponent = 0;
        while (*exponent_start >= '0' && *exponent_start <= '9') {
            exponent = exponent * 10 + (*exponent_start - '0');
            digits = 1;
            exponent_start++;
        }
        if (digits == 1) {
            cursor = exponent_start;
            double factor = 1.0;
            double power = 10.0;
            int remaining = exponent;
            while (remaining > 0) {
                if ((remaining & 1) != 0) {
                    factor *= power;
                }
                power *= power;
                remaining >>= 1;
            }
            value = exponent_negative ? value / factor : value * factor;
        }
    }
    if (end != 0) {
        *end = (char *)(any ? cursor : text);
    }
    return negative ? -value : value;
}

__attribute__((weak)) double atof(const char *text)
{
    return strtod(text, 0);
}

__attribute__((weak)) int sscanf(const char *text, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int converted = 0;
    const char *cursor = text;
    const char *fmt = format;
    while (*fmt != '\0') {
        if (*fmt == ' ' || *fmt == '\t' || *fmt == '\n') {
            while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
                cursor++;
            }
            fmt++;
            continue;
        }
        if (*fmt != '%') {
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
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r') {
            if (*fmt != 's' && *fmt != 'c') {
                cursor++;
            } else {
                break;
            }
        }
        if (*cursor == '\0') {
            break;
        }
        if (*fmt == 'u' || *fmt == 'x' || *fmt == 'X') {
            int base = (*fmt == 'u') ? 10 : 16;
            const char *start = cursor;
            if (base == 16 && cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X') && width != 1) {
                cursor += 2;
                if (width > 0) {
                    width -= 2;
                }
            }
            unsigned int value = 0;
            int consumed = 0;
            int any = 0;
            while (*cursor != '\0' && (width < 0 || consumed < width)) {
                int digit = -1;
                if (*cursor >= '0' && *cursor <= '9') {
                    digit = *cursor - '0';
                } else if (base == 16 && *cursor >= 'a' && *cursor <= 'f') {
                    digit = *cursor - 'a' + 10;
                } else if (base == 16 && *cursor >= 'A' && *cursor <= 'F') {
                    digit = *cursor - 'A' + 10;
                }
                if (digit < 0 || digit >= base) {
                    break;
                }
                value = value * (unsigned int)base + (unsigned int)digit;
                any = 1;
                consumed++;
                cursor++;
            }
            if (any == 0) {
                cursor = start;
                break;
            }
            unsigned int *out = va_arg(args, unsigned int *);
            *out = value;
            converted++;
        } else if (*fmt == 'd' || *fmt == 'i') {
            char *end = 0;
            long value = strtol(cursor, &end, 10);
            if (end == cursor) {
                break;
            }
            if (width >= 0 && (int)(end - cursor) > width) {
                end = (char *)(cursor + width);
            }
            int *out = va_arg(args, int *);
            *out = (int)value;
            cursor = end;
            converted++;
        } else if (*fmt == 'f' || *fmt == 'l' || *fmt == 'g' || *fmt == 'e') {
            int long_form = (*fmt == 'l');
            if (long_form) {
                fmt++;
            }
            char *end = 0;
            double value = strtod(cursor, &end);
            if (end == cursor) {
                break;
            }
            if (long_form || *fmt == 'g' || *fmt == 'e') {
                double *out = va_arg(args, double *);
                *out = value;
            } else {
                float *out = va_arg(args, float *);
                *out = (float)value;
            }
            cursor = end;
            converted++;
        } else if (*fmt == 's') {
            char *out = va_arg(args, char *);
            int written = 0;
            while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n' && (width < 0 || written < width)) {
                out[written] = *cursor;
                written++;
                cursor++;
            }
            out[written] = '\0';
            if (written == 0) {
                break;
            }
            converted++;
        } else if (*fmt == 'c') {
            char *out = va_arg(args, char *);
            *out = *cursor;
            cursor++;
            converted++;
        } else {
            break;
        }
        fmt++;
    }
    va_end(args);
    if (converted == 0 && *cursor == '\0') {
        return -1;
    }
    return converted;
}

__attribute__((weak)) double fabs(double value)
{
    return value < 0.0 ? -value : value;
}

__attribute__((weak)) float fabsf(float value)
{
    return value < 0.0f ? -value : value;
}

__attribute__((weak)) double floor(double value)
{
    double truncated = (double)(long long)value;
    return value < truncated ? truncated - 1.0 : truncated;
}

__attribute__((weak)) double ceil(double value)
{
    double truncated = (double)(long long)value;
    return value > truncated ? truncated + 1.0 : truncated;
}

__attribute__((weak)) float floorf(float value)
{
    return (float)floor((double)value);
}

__attribute__((weak)) float ceilf(float value)
{
    return (float)ceil((double)value);
}

__attribute__((weak)) double round(double value)
{
    return value >= 0.0 ? floor(value + 0.5) : ceil(value - 0.5);
}

__attribute__((weak)) float roundf(float value)
{
    return (float)round((double)value);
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
        term *= -x2 / ((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

static double wx_compat_cos_poly(double x)
{
    double term = 1.0;
    double sum = 1.0;
    double x2 = x * x;
    for (int n = 1; n <= 10; n++) {
        term *= -x2 / ((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

static void wx_compat_sin_cos(double value, double *out_sin, double *out_cos)
{
    double pi = 3.141592653589793;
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
    double sine = wx_compat_sin_poly(angle);
    double cosine = wx_compat_cos_poly(angle);
    if (quadrant == 0) {
        *out_sin = sine;
        *out_cos = cosine;
    } else if (quadrant == 1) {
        *out_sin = sine;
        *out_cos = -cosine;
    } else {
        *out_sin = sine;
        *out_cos = -cosine;
    }
}

__attribute__((weak)) double sin(double value)
{
    double sine = 0.0;
    double cosine = 0.0;
    wx_compat_sin_cos(value, &sine, &cosine);
    return sine;
}

__attribute__((weak)) double cos(double value)
{
    double sine = 0.0;
    double cosine = 0.0;
    wx_compat_sin_cos(value, &sine, &cosine);
    return cosine;
}

__attribute__((weak)) float sinf(float value)
{
    return (float)sin((double)value);
}

__attribute__((weak)) float cosf(float value)
{
    return (float)cos((double)value);
}

__attribute__((weak)) double tan(double value)
{
    double sine = 0.0;
    double cosine = 0.0;
    wx_compat_sin_cos(value, &sine, &cosine);
    if (cosine == 0.0) {
        return sine >= 0.0 ? 1e30 : -1e30;
    }
    return sine / cosine;
}

__attribute__((weak)) float tanf(float value)
{
    return (float)tan((double)value);
}

static double wx_compat_atan(double value)
{
    double pi = 3.141592653589793;
    if (value < 0.0) {
        return -wx_compat_atan(-value);
    }
    if (value > 1.0) {
        return pi / 2.0 - wx_compat_atan(1.0 / value);
    }
    double term = value;
    double sum = value;
    double x2 = value * value;
    for (int n = 1; n <= 16; n++) {
        term *= -x2;
        sum += term / (2 * n + 1);
    }
    return sum;
}

__attribute__((weak)) double atan(double value)
{
    return wx_compat_atan(value);
}

__attribute__((weak)) float atanf(float value)
{
    return (float)wx_compat_atan((double)value);
}

__attribute__((weak)) double atan2(double y, double x)
{
    double pi = 3.141592653589793;
    if (x > 0.0) {
        return wx_compat_atan(y / x);
    }
    if (x < 0.0) {
        if (y >= 0.0) {
            return wx_compat_atan(y / x) + pi;
        }
        return wx_compat_atan(y / x) - pi;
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

__attribute__((weak)) double asin(double value)
{
    double pi = 3.141592653589793;
    if (value >= 1.0) {
        return pi / 2.0;
    }
    if (value <= -1.0) {
        return -pi / 2.0;
    }
    return wx_compat_atan(value / sqrt(1.0 - value * value));
}

__attribute__((weak)) float asinf(float value)
{
    return (float)asin((double)value);
}

__attribute__((weak)) double acos(double value)
{
    double pi = 3.141592653589793;
    if (value <= -1.0) {
        return pi;
    }
    if (value >= 1.0) {
        return 0.0;
    }
    return pi / 2.0 - asin(value);
}

__attribute__((weak)) float acosf(float value)
{
    return (float)acos((double)value);
}

__attribute__((weak)) double exp(double value)
{
    double ln2 = 0.6931471805599453;
    int steps = (int)(value / ln2 + (value >= 0.0 ? 0.5 : -0.5));
    double reduced = value - steps * ln2;
    double term = 1.0;
    double sum = 1.0;
    for (int n = 1; n <= 14; n++) {
        term *= reduced / n;
        sum += term;
    }
    double scale = 1.0;
    if (steps >= 0) {
        for (int i = 0; i < steps; i++) {
            scale *= 2.0;
        }
    } else {
        for (int i = 0; i < -steps; i++) {
            scale *= 0.5;
        }
    }
    return sum * scale;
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
        sum += term / (2 * n + 1);
    }
    return exponent * 0.6931471805599453 + 2.0 * sum;
}

__attribute__((weak)) float logf(float value)
{
    return (float)log((double)value);
}

__attribute__((weak)) double log10(double value)
{
    return log(value) / 2.302585092994046;
}

__attribute__((weak)) float log10f(float value)
{
    return (float)log10((double)value);
}

__attribute__((weak)) double log2(double value)
{
    return log(value) / 0.6931471805599453;
}

__attribute__((weak)) float log2f(float value)
{
    return (float)log2((double)value);
}

__attribute__((weak)) double pow(double base, double exponent)
{
    if (exponent == 0.0) {
        return 1.0;
    }
    if (base == 0.0) {
        return exponent > 0.0 ? 0.0 : 1e30;
    }
    long long integer_exponent = (long long)exponent;
    if ((double)integer_exponent == exponent && base > -1e15 && base < 1e15) {
        double result = 1.0;
        unsigned long long remaining = exponent >= 0.0 ? (unsigned long long)integer_exponent : (unsigned long long)(-integer_exponent);
        double factor = exponent >= 0.0 ? base : 1.0 / base;
        while (remaining > 0) {
            if ((remaining & 1ULL) != 0ULL) {
                result *= factor;
            }
            factor *= factor;
            remaining >>= 1;
        }
        return result;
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

__attribute__((weak)) double ldexp(double value, int exponent)
{
    double scale = 1.0;
    int remaining = exponent >= 0 ? exponent : -exponent;
    double factor = exponent >= 0 ? 2.0 : 0.5;
    double power = factor;
    while (remaining > 0) {
        if ((remaining & 1) != 0) {
            scale *= power;
        }
        power *= power;
        remaining >>= 1;
    }
    return value * scale;
}

__attribute__((weak)) float ldexpf(float value, int exponent)
{
    return (float)ldexp((double)value, exponent);
}

__attribute__((weak)) double frexp(double value, int *exponent)
{
    if (value == 0.0) {
        *exponent = 0;
        return 0.0;
    }
    union {
        double input;
        uint64_t bits;
    } converter;
    converter.input = value;
    int biased = (int)((converter.bits >> 52) & 0x7FFU);
    *exponent = biased - 1022;
    converter.bits = (converter.bits & 0x800FFFFFFFFFFFFFULL) | (1022ULL << 52);
    return converter.input;
}

__attribute__((weak)) double modf(double value, int *integer_part)
{
    double truncated = (double)(long long)value;
    *integer_part = (int)truncated;
    return value - truncated;
}

__attribute__((weak)) double cbrt(double value)
{
    if (value == 0.0) {
        return 0.0;
    }
    double guess = value >= 0.0 ? value : -value;
    if (guess < 1.0) {
        guess = 1.0;
    }
    for (int i = 0; i < 40; i++) {
        guess = (2.0 * guess + value / (guess * guess)) / 3.0;
        if (guess < 0.0) {
            guess = -guess;
        }
    }
    return value < 0.0 ? -guess : guess;
}

__attribute__((weak)) double hypot(double x, double y)
{
    return sqrt(x * x + y * y);
}

__attribute__((weak)) double sinh(double value)
{
    return (exp(value) - exp(-value)) * 0.5;
}

__attribute__((weak)) double cosh(double value)
{
    return (exp(value) + exp(-value)) * 0.5;
}

__attribute__((weak)) double tanh(double value)
{
    double e = exp(2.0 * value);
    return (e - 1.0) / (e + 1.0);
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

__attribute__((weak)) int ungetc(int, FILE *)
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

#ifdef __cplusplus
}
#endif

#endif
