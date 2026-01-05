#include "syscall.h"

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

    UserThreadJoin(tId);

    PutString("Hello from parent thread, after the child thread\n");
} 