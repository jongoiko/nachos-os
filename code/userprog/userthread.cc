#include "userthread.h"
#include "system.h"
#include "thread.h"

static void StartUserThread(int args) {
    const int *params = (int*)args;
    int f = params[0], arg = params[1];
    currentThread->space->InitRegisters();
    currentThread->space->RestoreState();
    // We need to set the program counter to the address of the function to run.
    machine->WriteRegister(PCReg, f);
    machine->WriteRegister(NextPCReg, f + 4);
    // Note that the stack is assumed to be word-aligned, so subtracting 2 *
    // PageSize from it keeps it aligned.
    machine->WriteRegister(StackReg, machine->ReadRegister(StackReg) - 2 * PageSize);
    // Pass the thread function's argument through the stack.
    int stackPointer = machine->ReadRegister(StackReg);
    stackPointer -= 4;
    machine->WriteMem(stackPointer, 4, arg);
    machine->WriteRegister(StackReg, stackPointer);
    machine->WriteRegister(4, arg);
    machine->Run();
    ASSERT(FALSE);
}

int do_UserThreadCreate(int f, int arg) {
    Thread *newThread = new Thread("user thread"); // TODO: Unique thread name
    newThread->space = currentThread->space; // new thread will share the same space as the main thread's space.
    newThread->Fork(StartUserThread, (int) new int[2]{ f, arg });
    return 0;
}

void do_UserThreadExit(void) {
    currentThread->Finish();
}