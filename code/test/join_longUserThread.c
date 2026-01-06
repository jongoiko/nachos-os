#include "syscall.h"

void threadFunction(void* arg) {
    PutString("Hello from child thread!\n");
    UserThreadExit();
}

int main() {
    int test = 0;
    int tId = UserThreadCreate(threadFunction, &test);

    if (tId == -1) {
        PutString("Error in the creation of the child thread\n");
    }
    else {
        PutString("Hello from parent thread (no constraint on timing) \n");
    }

    // While loop to allow the child thread to potentially finish before the thread can join
    int counter = 0;
    while (counter < 10000) {
        counter++;
    }

    PutString("The parent thread is going to join on the child thread\n");
    UserThreadJoin(tId);

    PutString("Hello from parent thread, after the child thread\n");
} 