#include "syscall.h"

#define MAX_CWD_LENGTH 256
#define DIR "//a///"

void printCwd() {
    char buffer[MAX_CWD_LENGTH];
    PutString("Current directory is ");
    GetCurrentWorkingDirectory(buffer);
    PutString(buffer);
    PutString("\n");
}

int main() {
    printCwd();
    PutString("Switching to " DIR ".\n");
    int ret = SetCurrentWorkingDirectory(DIR);
    if (ret < 0) {
        PutString("setcwd failed!\n");
        Exit(1);
    }
    printCwd();
    PutString("Switching to ..\n");
    SetCurrentWorkingDirectory("..");
    printCwd();
    PutString("Switching to " DIR " again.\n");
    SetCurrentWorkingDirectory(DIR);
    printCwd();
}
