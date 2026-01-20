#include "syscall.h"

#define BLOCK_SIZE 1
#define FILE "test.txt"

sem_t output;

void readFile(void* arg) {
    char buffer[BLOCK_SIZE];
    int bytesRead;
    int fd = Open(FILE);
    if (fd == -1) {
        PutString("Error opening file");
        return;
    } else {
        PutString("File open\n");
    }
    do {
        bytesRead = Read(buffer, BLOCK_SIZE, fd);
        SemaphoreP(&output);
        PutString("Thread ");
        PutInt((int)arg);
        PutString(": Read ");
        PutInt(bytesRead);
        PutString(" bytes: ");
        for (int i = 0; i < bytesRead; i++) {
            PutChar(buffer[i]);
        }
        PutString("\n");
        SemaphoreV(&output);
    } while (bytesRead > 0);
    Close(fd);
}

int main() {
    SemaphoreCreate(&output, 1);
    UserThreadCreate(readFile, (void*)1);
    UserThreadCreate(readFile, (void*)2);
    UserThreadCreate(readFile, (void*)3);
    readFile(0);
    return 0;
}
