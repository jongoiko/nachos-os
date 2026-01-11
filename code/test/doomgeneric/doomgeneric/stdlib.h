#ifndef __STDLIB__
#define __STDLIB__

#include "stddef.h"

typedef unsigned int size_t;

void    *malloc(size_t);
void    *realloc(void *, size_t);
void    *calloc(size_t, size_t);
void     free(void *);

#endif