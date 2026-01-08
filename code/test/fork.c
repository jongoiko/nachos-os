#include "syscall.h"

int main()
{
    ForkExec("./userpages0");
    ForkExec("./userpages1");
    while (1);
}