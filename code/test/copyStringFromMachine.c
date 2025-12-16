/* copyStringFromMachine
 */

#include "syscall.h"
#define MAX_STRING_SIZE 10

void put(char* str, int n) {
  int i;
  for (i = 0; i < n; i++) {
    PutChar(str[i]);
  }
  PutChar('\n');
}


int main() {
  put("abcd", 4);
  copyStringFromMachine();

  Halt();
}
