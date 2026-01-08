#include "syscall.h"

#define THIS "ccc"
#define THAT "ddd"

const int N = 10; // Choose it large enough!

void f(void *s)
{
    for (int i = 0; i < N; i++) {
        PutString((char*)s);
    }
}

int main()
{
    UserThreadCreate(f, (void *) THIS);
    f((void*) THAT);
    while (1);
}