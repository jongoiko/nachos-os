#ifndef __STDIO__
#define __STDIO__

#include "syscall.h"
#include "stddef.h"
#include "doomtype.h"

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

typedef OpenFileId FILE;

int vsnprintf( char *buffer, size_t count, const char *format, ...  );
int snprintf(char *str, size_t str_m, const char *fmt, /*args*/ ...);
int printf(const char *format, ...);

void putchar(int c);
void puts(char *s);

int sscanf(const char *buffer, const char *format, ...);

FILE *fopen(const char *filename, const char *mode);
int fclose(FILE *stream);
int ftell(FILE *stream);
int fseek(FILE *pointer, long int offset, int position);
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite( const void *buffer, size_t size, size_t count, FILE *stream );

int remove(const char* pathname);
int rename (const char *old_name, const char *new_name);

int mkdir(const char *path, int mode);

#endif