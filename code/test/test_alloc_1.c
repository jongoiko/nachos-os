#include "syscall.h"
#include "liballoc.h"

/**
 * Simple allocation test
 */

int main(){
    PutString("Starting main...\n");

    int *a = (int*)PREFIX(malloc)(sizeof(int));
    PutString("Allocated memory at ");
    PutInt((int)a);
    PutChar('\n');

    *a = 42;
    PutString("Put 42 at this memory location, and the actual value inside is: ");
    PutInt(*a);
    PutChar('\n');

    PREFIX(free)(a);
    PutString("Freed the memory location\n");
}