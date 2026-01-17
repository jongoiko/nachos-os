#include "string.h"
#include "stdlib.h"

size_t strlen(const char *str) {
  const char *s;
  for (s = str; *s; ++s)
    ;
  return (s - str);
}

// Source - https://stackoverflow.com/a
// Posted by Enno, modified by community. See post 'Timeline' for change history
// Retrieved 2026-01-11, License - CC BY-SA 4.0
char *strdup(const char *s) {
  char *str;
  size_t size = strlen(s) + 1;

  str = malloc(size);
  if (str) {
    memcpy(str, s, size);
  }
  return str;
}

// https://github.com/gcc-mirror/gcc/blob/master/libiberty/strrchr.c
char *strrchr(const char *s, int c) {
  char *rtnval = 0;
  do {
    if (*s == c)
      rtnval = (char *)s;
  } while (*s++);
  return (rtnval);
}

// Source - https://stackoverflow.com/a
// Posted by Gianluca Ghettini, modified by community. See post 'Timeline' for
// change history Retrieved 2026-01-11, License - CC BY-SA 4.0
int strcmp(const char *s1, const char *s2) {
  while (*s1 && (*s1 == *s2)) {
    s1++;
    s2++;
  }
  return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

char *strchr(const char *s, int c) {
  do {
    if (*s == c) {
      return (char *)s;
    }
  } while (*s++);
  return (0);
}

int strncmp(const char *s1, const char *s2, size_t n) {
  if (n == 0)
    return 0;
  while (n--) {
    unsigned char a = (unsigned char)*s1++;
    unsigned char b = (unsigned char)*s2++;
    if (a < b)
      return -1;
    if (a > b)
      return +1;
    if (a == '\0')
      return 0;
  }
  return 0;
}

static char tolower(char c) {
  if (c >= 'A' && c <= 'Z') {
    return c - 'A' + 'a';
  }
  return c;
}

int strcasecmp(const char *s1, const char *s2) {
  while (*s1 && (tolower(*s1) == tolower(*s2))) {
    s1++;
    s2++;
  }
  return tolower(*(const unsigned char *)s1) -
         tolower(*(const unsigned char *)s2);
}

int strncasecmp(const char *s1, const char *s2, size_t n) {
  if (n == 0)
    return 0;
  while (n--) {
    unsigned char a = tolower((unsigned char)*s1++);
    unsigned char b = tolower((unsigned char)*s2++);
    if (a < b)
      return -1;
    if (a > b)
      return +1;
    if (a == '\0')
      return 0;
  }
  return 0;
}

const char *strstr(const char *s1, const char *s2) {
  const char *p = s1;
  const size_t len = strlen(s2);

  if (!len)
    return s1;

  for (; (p = strchr(p, *s2)) != 0; p++) {
    if (strncmp(p, s2, len) == 0)
      return (char *)p;
  }
  return (0);
}

char *strncpy(char *dest, const char *src, size_t n) {
  size_t i;

  for (i = 0; i < n && src[i] != '\0'; i++)
    dest[i] = src[i];
  for (; i < n; i++)
    dest[i] = '\0';

  return dest;
}

void *memchr(const void *buf, int c, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (((char *)buf)[i] == (char)c) {
      return (void *)(buf + i);
    }
  }
  return NULL;
}