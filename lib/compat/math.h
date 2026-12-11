/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPAT_MATH_H
#define WX_COMPAT_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

double sin(double value);
double cos(double value);
double tan(double value);
double asin(double value);
double acos(double value);
double atan(double value);
double atan2(double y, double x);
double sinh(double value);
double cosh(double value);
double tanh(double value);
double exp(double value);
double log(double value);
double log2(double value);
double log10(double value);
double pow(double base, double exponent);
double sqrt(double value);
double cbrt(double value);
double hypot(double x, double y);
double ceil(double value);
double floor(double value);
double fabs(double value);
double fmod(double x, double y);
double remainder(double x, double y);
double round(double value);
float roundf(float value);
double ldexp(double value, int exponent);
double frexp(double value, int *exponent);
double modf(double value, int *integer_part);
float sinf(float value);
float cosf(float value);
float tanf(float value);
float asinf(float value);
float acosf(float value);
float atanf(float value);
float atan2f(float y, float x);
float expf(float value);
float logf(float value);
float log2f(float value);
float log10f(float value);
float powf(float base, float exponent);
float sqrtf(float value);
float ceilf(float value);
float floorf(float value);
float fabsf(float value);
float fmodf(float x, float y);
float ldexpf(float value, int exponent);

#ifdef __cplusplus
}
#endif

#ifndef isnan
#define isnan(value) ((value) != (value))
#endif

#endif
