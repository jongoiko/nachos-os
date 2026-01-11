#include "syscall.h"
#include "liballoc.h"

/**
 * Multithrexad allocation testing
 */

void alloc1(void *arg) {
    int **v = (int**) arg;
    *v = (int*)PREFIX(malloc)(sizeof(int));
    PutString("Allocated memory at ");
    PutInt((int)*v);
    PutString(" in the 1st thread! And going to put 43 in it. \n");

    **v = 43;
}

void alloc2(void *arg) {
    int **v = (int**) arg;
    *v = (int*)PREFIX(malloc)(sizeof(int));
    PutString("Allocated memory at ");
    PutInt((int)*v);
    PutString(" in the 2nd thread! And going to put 44 in it. \n");

    **v = 44;
}

int main(){
    PutString("Starting main...\n");
    int *b = 0;
    int *c = 0;

    int th1 = UserThreadCreate(alloc1, &b);
    int th2 = UserThreadCreate(alloc2, &c);

    int *a = (int*)PREFIX(malloc)(sizeof(int));
    PutString("Allocated memory at ");
    PutInt((int)a);
    PutString(" in the main thread! And going to put 42 in it. \n");

    *a = 42;
    
    UserThreadJoin(th1);
    UserThreadJoin(th2);
    
    PutString("In the memory location ");
    PutInt((int)a);
    PutString(" we have ");
    PutInt(*a);
    PutChar('\n');

    PutString("In the  memory location ");
    PutInt((int)b);
    PutString(" we have ");
    PutInt(*b);
    PutChar('\n');

    PutString("In the memory location ");
    PutInt((int)c);
    PutString(" we have ");
    PutInt(*c);
    PutChar('\n');

    PREFIX(free)(a);
    PREFIX(free)(b);
    PREFIX(free)(c);
    PutString("Freed the memory locations\n");
}