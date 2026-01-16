#include "syscall.h"

int main() {
  PutString("Creating directory dir\n");
  int ret = CreateDirectory("dir");
  if (ret < 0) {
    PutString("Directory creation failed\n");
  }
}