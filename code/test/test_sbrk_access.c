#include "syscall.h"

int main() {
    PutString("Hey, before Sbrk ! \n");
    int *newSpace = (int*)Sbrk(10);
    PutString("Hey, after Sbrk ! \n");

    (*newSpace) = 6;
    PutString("Trying to put 6 in that space, what we really have is ");
    PutInt(*(newSpace));
    PutString(" at the adress ");
    PutInt((int)newSpace);
    PutChar('\n');

    return 0;
}