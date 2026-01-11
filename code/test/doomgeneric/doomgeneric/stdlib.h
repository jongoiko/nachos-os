#ifndef __STDLIB__
#define __STDLIB__

#include "stddef.h"

typedef unsigned int size_t;

void    *malloc(size_t);
void    *realloc(void *, size_t);
void    *calloc(size_t, size_t);
void     free(void *);

void exit(int status);
int atoi(const char *num);
unsigned int atoui(const char *num);
long atol(const char *num);
unsigned long atoul(const char *num);

int abs(int i);

#endif