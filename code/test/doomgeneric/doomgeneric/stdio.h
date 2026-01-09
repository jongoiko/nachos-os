#ifndef __STDIO__
#define __STDIO__

#include "syscall.h"
#include "doomtype.h"

typedef OpenFileId FILE;

int snprintf(char *str, size_t str_m, const char *fmt, /*args*/ ...);

#endif