#include "syscall.h"

#define ITERS 20
#define INCREMENT 200

int sharedCounter = 0;
sem_t mutex, condvar;

void doIncrements(char *msg) {
    for (int i = 0; i < ITERS; i++) {
        SemaphoreP(&mutex);
        PutString(msg);
        PutString("Counter value ");
        PutInt(sharedCounter);
        for (int j = 0; j < INCREMENT; j++) {
            sharedCounter++;
        }
        PutString(" -> ");
        PutInt(sharedCounter);
        PutChar('\n');
        SemaphoreV(&mutex);
    }
}

void threadFunction(void *arg) {
    doIncrements("Child thread incrementing\n");
    SemaphoreV(&condvar);
    UserThreadExit();
}

int main() {
    SemaphoreCreate(&mutex, 1);
    SemaphoreCreate(&condvar, 0);
    UserThreadCreate(threadFunction, 0);
    doIncrements("Main thread incrementing\n");
    SemaphoreP(&condvar);
    if (sharedCounter == 2 * ITERS * INCREMENT) {
        PutString("Mutex + condition variable worked correctly!\n");
    } else {
        PutString("ERROR: Expected counter value ");
        PutInt(2 * ITERS * INCREMENT);
        PutString(", actual value ");
        PutInt(sharedCounter);
        PutChar('\n');
    }
}
