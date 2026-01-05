#include "syscall.h"

#define NULL 0
#define N_THREADS 4

void grandGrandChildThreadFunction(void *arg) {
    PutString("Hello from grandgrandchild thread!\n");
    UserThreadExit();
}

void grandChildThreadFunction(void *arg) {
    PutString("Hello from grandchild thread!\n");
    UserThreadCreate(grandGrandChildThreadFunction, NULL);
    UserThreadExit();
}

void threadFunction(void *arg) {
    PutString("Hello from child thread!\n");
    UserThreadCreate(grandChildThreadFunction, NULL);
    UserThreadExit();
}

int main() {
    for (int i = 0; i < N_THREADS; i++) {
        UserThreadCreate(threadFunction, NULL);
    }
    while (1);
}
