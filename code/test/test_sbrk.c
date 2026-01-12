#include "syscall.h"

int main() {
    PutString("Hey, before Sbrk ! \n");
    Sbrk(10);
    PutString("Hey, after Sbrk ! \n");
    return 0;
}