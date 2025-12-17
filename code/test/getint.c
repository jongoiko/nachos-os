#include "syscall.h"

int main() {
    int value;
    if (GetInt(&value) != 1 || value < 0) {
        PutChar('x');
        Halt();
    }
    for (int i = 0; i < value; i++) {
        PutChar('.');
    }
    PutChar('\n');
    Halt();
}
