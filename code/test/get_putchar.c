#include "syscall.h"

int main() {
  int c;
  while ((c = GetChar()) > 0) {
    PutChar(c);
  }
  Halt();
}