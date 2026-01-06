#include "userthread.h"
#include "system.h"
#include "thread.h"
#include "synch.h"

static void StartUserThread(int args) {
    const int *params = (int*)args;
    int f = params[0], arg = params[1];
    currentThread->space->InitRegisters();
    currentThread->space->RestoreState();
    // We need to set the program counter to the address of the function to run.
    machine->WriteRegister(PCReg, f);
    machine->WriteRegister(NextPCReg, f + 4);
    machine->WriteRegister(StackReg,
        currentThread->space->GetThreadStackIDStackTop(currentThread->threadStackID));
    // Pass the thread function's argument through the stack.
    int stackPointer = machine->ReadRegister(StackReg);
    DEBUG('a', "Setting initial stack pointer of thread ID %d to %d\n",
        currentThread->threadStackID, stackPointer);
    stackPointer -= 4;
    machine->WriteMem(stackPointer, 4, arg);
    machine->WriteRegister(StackReg, stackPointer);
    machine->WriteRegister(4, arg);
    machine->Run();
    ASSERT(FALSE);
}

int do_UserThreadCreate(int f, int arg) {
    Thread *newThread = new Thread("user thread"); // TODO: Unique thread name
    newThread->space = currentThread->space;
    newThread->threadStackID = newThread->space->GetNewThreadStackID();
    if (newThread->threadStackID < 0) {
        return -1;
    }
    int thId = newThread->Fork(StartUserThread, (int) new int[2]{ f, arg });
    return thId;
}

void do_UserThreadExit(void) {
    currentThread->space->FinishThread(currentThread->threadStackID);
    currentThread->Finish();
}

int do_UserThreadJoin(int threadID) {
    ThreadStateInfo *thSem = currentThread->space->GetThreadIDStateInfo(threadID);
    
    // Handle the case where there is a problem with the thread specified by the user
    if (thSem == NULL) {
        DEBUG('a', "The thread's id is incorrect\n");
        return -1;
    }

    thSem->lock->P();
    // We join and wait only if the thread is not already finished
    if (!thSem->finished) {
        thSem->numThreadWaiting++;
        thSem->lock->V();
        thSem->state->P();
    }

    return 0;
}