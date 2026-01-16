#include "syscall.h"

int main() {
  PutString("Removing directory dir\n");
  int ret = Remove("dir");
  if (ret < 0) {
    PutString("Directory deletion failed\n");
  }
}