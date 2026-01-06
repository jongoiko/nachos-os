#include "syscall.h"

#define NULL 0

int childDone = 0;

void threadFunction(void *arg) {
    int iters = *(int*)arg;
    for (int i = 0; i < iters; i++) {
        PutString("Hello from child thread!\n");
        PutChar('c');
        PutChar('\n');
    }
    childDone = 1;
    UserThreadExit();
}

int main() {
    int iters = 10;
    UserThreadCreate(threadFunction, &iters);
    for (int i = 0; i < iters; i++) {
        PutString("Hello from parent thread!\n");
        PutChar('p');
        PutChar('\n');
    }
    while (!childDone);
}
