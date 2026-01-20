#include "syscall.h"

int main() {
    char read_msg_cons[50];
    int bn_read = Read(read_msg_cons, sizeof(read_msg_cons), 0); // reads from 0 (console) , stores in read_msg_cons
    if (bn_read > 0) {

        // PutInt(bn_read);
        Create("usr.txt");
        int fd = Open("usr.txt");
        // PutString("\n");
        // PutInt(fd);

        Write(read_msg_cons, bn_read, fd); // this is ok
        Close(fd);
    }
    return 0;
}
