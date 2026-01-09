#ifndef __STRING__
#define __STRING__

#include "doomtype.h"

// Defined in libgcc.c
void *memset(void *s, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);

#endif

