#include "syscall.h"

#define FILE "test.txt"

int main() {
    Create(FILE);
    int fd = Open(FILE);
    int ret = Remove(FILE);
    if (ret < 0) {
        PutString("Remove failed because file is open\n");
    } else {
        PutString("Remove succeeded even with file open!\n");
        return -1;
    }
    Close(fd);
    ret = Remove(FILE);
    if (ret < 0) {
        PutString("Remove failed!\n");
        return -1;
    } else {
        PutString("Remove succeeded!\n");
    }
    return 0;
}
