#include "userthread.h"
#include "system.h"
#include "thread.h"

static void StartUserThread(int args) {
    const int *params = (int*)args;
    int f = params[0], arg = params[1], executeThreadStub = params[2];
    currentThread->space->InitRegisters();
    currentThread->space->RestoreState();
    // We need to set the program counter to the address of the function to run.
    machine->WriteRegister(PCReg, executeThreadStub);
    machine->WriteRegister(NextPCReg, executeThreadStub + 4);
    machine->WriteRegister(2, f);
    machine->WriteRegister(StackReg,
        currentThread->space->GetThreadIDStackTop(currentThread->threadID));
    // Pass the thread function's argument through the stack.
    int stackPointer = machine->ReadRegister(StackReg);
    DEBUG('a', "Setting initial stack pointer of thread ID %d to %d\n",
        currentThread->threadID, stackPointer);
    stackPointer -= 4;
    machine->WriteMem(stackPointer, 4, arg);
    machine->WriteRegister(StackReg, stackPointer);
    machine->WriteRegister(4, arg);
    machine->Run();
    ASSERT(FALSE);
}

int do_UserThreadCreate(int f, int arg, int executeThreadStub) {
    Thread *newThread = new Thread("user thread"); // TODO: Unique thread name
    newThread->space = currentThread->space;
    newThread->threadID = newThread->space->GetNewThreadID();
    if (newThread->threadID < 0) {
        return -1;
    }
    newThread->Fork(StartUserThread, (int) new int[3]{ f, arg, executeThreadStub });
    return newThread->threadID;
}

void do_UserThreadExit(void) {
    currentThread->space->FinishThread(currentThread->threadID);
    currentThread->Finish();
}