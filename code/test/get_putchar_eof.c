#include "syscall.h"

int main() {
  while (!CheckEOF()) {
    PutChar(GetChar());
  }
  Halt();
}