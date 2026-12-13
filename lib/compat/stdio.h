/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPAT_STDIO_H
#define WX_COMPAT_STDIO_H

#include <stddef.h>

typedef struct wx_compat_file FILE;

#ifdef __cplusplus
extern "C" {
#endif

#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

FILE *fopen(const char *path, const char *mode);
int fclose(FILE *file);
size_t fread(void *buffer, size_t size, size_t count, FILE *file);
size_t fwrite(const void *buffer, size_t size, size_t count, FILE *file);
int fseek(FILE *file, long offset, int whence);
long ftell(FILE *file);
void rewind(FILE *file);
int fgetc(FILE *file);
int fputc(int character, FILE *file);
int feof(FILE *file);
int ungetc(int character, FILE *file);
int sscanf(const char *text, const char *format, ...);
int ferror(FILE *file);

#ifdef __cplusplus
}
#endif

#endif
