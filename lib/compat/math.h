/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPAT_MATH_H
#define WX_COMPAT_MATH_H

#define isnan(value) ((value) != (value))

#ifdef __cplusplus
extern "C" {
#endif

double fabs(double value);
float fabsf(float value);
double sqrt(double value);
float sqrtf(float value);
double pow(double base, double exponent);
float powf(float base, float exponent);
double sin(double value);
float sinf(float value);
double cos(double value);
float cosf(float value);
double tan(double value);
float tanf(float value);
double atan2(double y, double x);
float atan2f(float y, float x);
double exp(double value);
float expf(float value);
double log(double value);
float logf(float value);
double floor(double value);
float floorf(float value);
double ceil(double value);
float ceilf(float value);
double fmod(double x, double y);
float fmodf(float x, float y);
double ldexp(double value, int exponent);
float ldexpf(float value, int exponent);
double round(double value);
float roundf(float value);
double acos(double value);
float acosf(float value);
double asin(double value);
float asinf(float value);

#ifdef __cplusplus
}
#endif

#endif
