#ifndef __STRING__
#define __STRING__

#include "doomtype.h"
#include "stddef.h"

// Defined in libgcc.c
void *memset(void *s, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);

size_t strlen(const char *str);
char *strdup(const char *s);
char *strrchr(const char *s, int c);
int strcmp(const char *s1, const char *s2);
int strcasecmp(const char *s1, const char *s2);
int strncasecmp(const char *s1, const char *s2, size_t n);

int strncmp(const char *s1, const char *s2, size_t n);
char *strchr(const char *s, int c);
const char *strstr(const char *s1, const char *s2);

char *strncpy(char *dest, const char *src, size_t n);
void *memchr(const void *buf, int c, size_t count);

float atof(const char *string);

#endif

