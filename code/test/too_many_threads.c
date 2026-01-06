#include "syscall.h"

#define NULL 0

void threadFunction(void *arg) {
    while (1);
    UserThreadExit();
}

int main() {
    int numThreads = 0, returnValue = 0;
    while (returnValue >= 0) {
        numThreads++;
        returnValue = UserThreadCreate(threadFunction, NULL);
    }
    PutInt(numThreads);
    PutChar('\n');
    while (1);
}
