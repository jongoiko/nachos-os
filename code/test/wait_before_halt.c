/* halt.c
 *	Simple program to test whether running a user program works.
 *
 *	Just do a "syscall" that shuts down the OS.
 *
 * 	NOTE: for some reason, user programs with global data structures
 *	sometimes haven't worked in the Nachos environment.  So be careful
 *	out there!  One option is to allocate data structures as
 * 	automatics within a procedure, but if you do this, you have to
 *	be careful to allocate a big enough stack to hold the automatics!
 */

#include "syscall.h"


void ThreadFunc(void * arg) {
    // Simulate some work in the thread
    PutString("string for test form some thread\n");
    
    for (int loop = 0; loop < 1000000; loop++) {
        ;;
    }
    PutString("thread finished\n");
    UserThreadExit();
}

int main() {
    // we want to create 4 threads
    int i;
    for (i = 0; i < 4; i++) {
        UserThreadCreate(ThreadFunc,&i);
        PutString("thread created\n");
    }
    PutString("all threads created\n");
    Halt();
    PutString("after halt \n");
    /* not reached */
    return 0;
}
