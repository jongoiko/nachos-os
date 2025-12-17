#include "syscall.h"

void put(char *s) {
  while (*s) {
    PutChar(*s);
    s++;
  }
}

int main() {
  char string[12];
  GetString(string, 12);
  put(string);
  Halt();
}