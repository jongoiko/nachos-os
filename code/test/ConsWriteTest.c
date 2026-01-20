#include "syscall.h"

int main(){
    char msg[] = "Hello bouffon!";
    Write(msg, sizeof(msg), 1); // writes at fd 1 (stdout)
    // Close(1);
//     Assertion failed: line 72, file "../userprog/bitmap.cc"
//     Aborted (core dumped)

    return 0;
}