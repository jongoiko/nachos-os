#include "ctype.h"

int isspace(int c) {
  return ((c == ' ') || (c == '\n') || (c == '\t'));
}

int toupper(int c) {
  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 'A';
  }
  return c;
}

int isalpha(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int isupper(int c) {
  return c >= 'A' && c <= 'Z';
}