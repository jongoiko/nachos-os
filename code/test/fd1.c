#include "syscall.h"

#define FILE "test.txt"

int main() {
  char *buffer = "Hello world\n";
  const int buflen = 12;
  Write(buffer, buflen, 1);
  Close(1);
  Create(FILE);
  int fd = Open(FILE);
  PutString("File descriptor is ");
  PutInt(fd);
  PutString("\n");
  Write(buffer, buflen, fd);
  Close(fd);
}