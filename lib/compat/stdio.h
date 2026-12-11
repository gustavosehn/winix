/*
 * Winix Engine - Copyright (C) 2026 Gustavo Sehn
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WX_COMPAT_STDIO_H
#define WX_COMPAT_STDIO_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct wx_file wx_file_t;
typedef wx_file_t FILE;

#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

FILE *fopen(const char *path, const char *mode);
int fclose(FILE *file);
size_t fread(void *buffer, size_t size, size_t count, FILE *file);
size_t fwrite(const void *buffer, size_t size, size_t count, FILE *file);
int fseek(FILE *file, long offset, int origin);
long ftell(FILE *file);
void rewind(FILE *file);
int fgetc(FILE *file);
int fputc(int character, FILE *file);
int ungetc(int character, FILE *file);
int feof(FILE *file);
int ferror(FILE *file);
void perror(const char *message);
int remove(const char *path);
int rename(const char *old_path, const char *new_path);
int printf(const char *format, ...);
int fprintf(FILE *file, const char *format, ...);
int sprintf(char *buffer, const char *format, ...);
int snprintf(char *buffer, size_t size, const char *format, ...);
int sscanf(const char *text, const char *format, ...);
int scanf(const char *format, ...);
int fscanf(FILE *file, const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif
