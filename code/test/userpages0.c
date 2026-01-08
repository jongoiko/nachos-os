#include "syscall.h"

#define THIS "aaa"
#define THAT "bbb"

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