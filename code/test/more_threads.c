#include "syscall.h"

#define NULL 0
#define N_THREADS 4

const char *ggcMessage = "Hello from grandgrandchild thread!\n";

void grandGrandChildThreadFunction(void *arg) {
    PutString((char*)arg);
}

void grandChildThreadFunction(void *arg) {
    PutString("Hello from grandchild thread!\n");
    UserThreadCreate(grandGrandChildThreadFunction, (void*)ggcMessage);
}

void threadFunction(void *arg) {
    PutString("Hello from child thread!\n");
    UserThreadCreate(grandChildThreadFunction, NULL);
}

int main() {
    for (int i = 0; i < N_THREADS; i++) {
        UserThreadCreate(threadFunction, NULL);
    }
    while (1);
}
