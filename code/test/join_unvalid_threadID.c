#include "syscall.h"

int main() {
    PutString("Hello from parent thread \n");
    UserThreadJoin(16);
} 