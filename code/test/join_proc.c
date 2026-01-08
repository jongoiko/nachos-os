#include "syscall.h"

int main()
{
    PutString("Launching putchar...\n");
    SpaceId pid = ForkExec("putchar");
    int exitCode;
    Join(pid, &exitCode);
    PutString("putchar (PID ");
    PutInt(pid);
    PutString(") finished with exit code ");
    PutInt(exitCode);
    PutString(".\nLaunching putchar_return_neg...\n");
    pid = ForkExec("putchar_return_neg");
    Join(pid, &exitCode);
    PutString("putchar_return_neg (PID ");
    PutInt(pid);
    PutString(") finished with exit code ");
    PutInt(exitCode);
    PutString(".\n");
    PutString("Attempting to join invalid PID 1234:\n");
    int ret = Join(1234, &exitCode);
    PutString("Join returned ");
    PutInt(ret);
    PutString(".\n");
}