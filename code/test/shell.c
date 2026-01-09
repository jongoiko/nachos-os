#include "syscall.h"

#define MAX_CMD 128 // 128 characteres 

void StripNewline(char *s) // s is the string to modify
{
    int i = 0;
    while (s[i] != '\0') {
        if (s[i] == '\n') {
            s[i] = '\0';
            return;
        }
        i++;
    }
}

int CheckCMD(char *a, char *b) // kinda same thing as strcmp 
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return 0;
        i++;
    }
    if((a[i] == '\0' && b[i] == '\0')== 1){ // both strings end at the same index (len a == len b)
        return 1; // true
    }
    return 0; // false
}

int main()
{
    char cmd[MAX_CMD];

    while (1) {
        PutString("-enter your cmd to execute- ");

        GetString(cmd, MAX_CMD);
        StripNewline(cmd); // put a null terminator at the end of the string

        if (cmd[0] == '\0'){ // empty cmd (enter)
            continue;
        }


        if (CheckCMD(cmd, "exit")) { // terminate the shell
            PutString("bye bye\n");
            Halt();
        }

        // seems not to get inside this statement for now
        if (CheckEOF()) {
        PutString("\n we are in ctrl D \n");
        Halt();
        }

        int pid = ForkExec(cmd);
        if (pid < 0) {
            PutString(" ForkExec failed bro \n");
            continue;
        }

        int status;
        int ret = Join(pid, &status);

        PutString(" pid="); // returned val of fork exec
        PutInt(pid);
        PutString(" join= "); // should be 0 in case of success (returned val of join)
        PutInt(ret);
        PutString(" status= "); // should be the exit status of the child (also 0)
        PutInt(status);
        PutString("\n");
    }

    return 0;
}
