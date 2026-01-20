#include "syscall.h"

int main() {
    Create("t");

    int fd = Open("t");

    Write("HELLO this is team i speaking lets test broooo long long long msg\n", 66, fd);

    Close(fd);
    return 0;
}

