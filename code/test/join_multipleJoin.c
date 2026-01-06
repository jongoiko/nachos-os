#include "syscall.h"

void waitFunction(void* arg){
    int* threadToWait = (int*) arg;
    UserThreadJoin(*threadToWait);
    PutString("Hello from child thread 2! (After child thread 1)\n");
    UserThreadExit();
}

void threadFunction(void* arg) {
    PutString("Hello from child thread 1!\n");
    UserThreadExit();
}

int main() {
    int test = 0;
    int tId1 = UserThreadCreate(threadFunction, &test);
    int tId2 = UserThreadCreate(waitFunction, &tId1);

    if (tId1 == -1 || tId2 == -1) {
        PutString("Error in the creation of the child threads\n");
    }
    else {
        PutString("Hello from parent thread, no constraint with any user threads\n");
    }

    UserThreadJoin(tId1);

    PutString("Hello from parent thread, after the child 1 thread, no constraint with the child 2\n");

    UserThreadJoin(tId2);

    PutString("Hello from parent thread, after the child 1 thread and the child 2 thread\n");
} 