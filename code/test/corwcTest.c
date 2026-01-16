#include "syscall.h"

int main() {

    // test 1 : open error
    int fd = Open("test1.txt");
    if (fd == -1) {
        PutString("Error opening file (this is ok and correct)\n");
        // return -1;
    }
    else {
        PutString(" open is ok (should not be)\nif you see this, something went wrong\n");
    }

    // test 2 : create the file and open again 

    Create("test1.txt"); // maybe changing the semantics of create to return true/false 
    PutString("file created (maybe), now we gonna try open it\n");

    fd = Open("test1.txt");
    if (fd == -1) {
        PutString("this message shouldn't have been displayed bro,\nyou are here, you messed up!");
    }
    else {
        PutString("file opened successfully, we gonna write \n");
    }
    
    //test 3 : write into the created file

    char *msg = "Hello bouffon!\0";
    int bytesWritten = Write(msg, 14, fd); //same fd we opened
    PutInt(bytesWritten);

    if (bytesWritten == -1) { // treat write error
        PutString("Error in write\n");
        Close(fd);
        return -1;
    }    else {
        PutString("the msg is written, gonna read\n");
        Close(fd);
    }

    fd = Open("test1.txt");
    //test 4 : read from the file
    char buffer[128];
    int bytesRead = Read(buffer, bytesWritten, fd);
    if (bytesRead == -1) {
        PutString("Error reading file\n");
        Close(fd);
        // return -1;
    }
    else {
        PutString("Read was successful\n nb of bytes read : ");
        PutInt(bytesRead);
        PutString("\n");
    } // but how can i see what is in the buffer?

    buffer[bytesRead] = '\0';
    PutString(buffer); // should print "Hello bouffon!" on the console  

    Close(fd); // i want to change the semantics of close maybe?? making it return true/false so that we know if the file is closed ?? 
    // or we should print the number of pointers that are pointing to the file (so that we know how many processes are using it)
    return 0;
}
