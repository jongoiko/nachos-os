#include "syscall.h"

int main() {
    Create("t");

    int fd = Open("t");

    Write("HELLO this is team i speaking lets test long long long msg\n", 60, fd);

    Close(fd);
    return 0;
}

