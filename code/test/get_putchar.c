#include "syscall.h"

int main() {
  for (;;) {
    char c = GetChar();
    PutChar(c);
  }
  Halt();
}