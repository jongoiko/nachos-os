// exception.cc
//      Entry point into the Nachos kernel from user programs.
//      There are two kinds of things that can cause control to
//      transfer back to here from user code:
//
//      syscall -- The user code explicitly requests to call a procedure
//      in the Nachos kernel.  Right now, the only function we support is
//      "Halt".
//
//      exceptions -- The user code does something that the CPU can't handle.
//      For instance, accessing memory that doesn't exist, arithmetic errors,
//      etc.
//
//      Interrupts (which can also cause control to transfer from user
//      code into the Nachos kernel) are handled elsewhere.
//
// For now, this only handles the Halt() system call.
// Everything else core dumps.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "syscall.h"
#include "system.h"
#include "userthread.h"
#include <cstring>
#include <string>

#define MAX_FILENAME_LENGTH 256
#define BUFF_SIZE 256

//----------------------------------------------------------------------
// UpdatePC : Increments the Program Counter register in order to resume
// the user program immediately after the "syscall" instruction.
//----------------------------------------------------------------------
static void UpdatePC() {
    int pc = machine->ReadRegister(PCReg);
    machine->WriteRegister(PrevPCReg, pc);
    pc = machine->ReadRegister(NextPCReg);
    machine->WriteRegister(PCReg, pc);
    pc += 4;
    machine->WriteRegister(NextPCReg, pc);
}

// Utility function to copy a NULL-terminated string from the host memory to the
// MIPS processor's memory.
// Following fgets(), we copy at most size - 1 non-NULL characters, and always
// write a terminating NULL byte.
static void copyStringToMachine(const char *from, int to, unsigned size) {
    for (unsigned i = 0; i < size; i++) {
        const char c = from[i];
        machine->WriteMem(to + i, 1, c);
        if (c == '\0') {
            break;
        }
    }
}

//----------------------------------------------------------------------
// ExceptionHandler
//      Entry point into the Nachos kernel.  Called when a user program
//      is executing, and either does a syscall, or generates an addressing
//      or arithmetic exception.
//
//      For system calls, the following is the calling convention:
//
//      system call code -- r2
//              arg1 -- r4
//              arg2 -- r5
//              arg3 -- r6
//              arg4 -- r7
//
//      The result of the system call, if any, must be put back into r2.
//
// And don't forget to increment the pc before returning. (Or else you'll
// loop making the same system call forever!
//
//      "which" is the kind of exception.  The list of possible exceptions
//      are in machine.h.
//----------------------------------------------------------------------

void copyStringFromMachine(int from, char *to, unsigned size) {
    for (unsigned i = 0; i < size; i++) {
        machine->ReadMem(from + i, 1, (int*) &to[i]);
        if (to[i] == '\0') {
            break;
        }
    }
}

static void execNewProcess(int arg) {
    AddrSpace *space = currentThread->space;
    space->InitRegisters();
    space->RestoreState();
    currentThread->threadStackID = space->GetNewThreadStackID();
    machine->WriteRegister(StackReg,
        space->GetThreadStackIDStackTop(currentThread->threadStackID));
    machine->Run();
    ASSERT(FALSE);
}

static void removeDuplicateSlashes(std::string *str) {
    bool removing = false;
    for (unsigned i = 0; i < str->size(); i++) {
        if ((*str)[i] != '/') {
            removing = false;
        } else {
            if (removing) {
                str->erase(i, 1);
                i--;
            }
            removing = true;
        }
    }
}

static std::string *appendWorkingDirectory(const char *origPath) {
    if (strlen(origPath) < 1) {
        return NULL;
    }
    std::string pathString = origPath;
    std::string cwdString = currentThread->space->GetCurrentWorkingDirectory();
    if (origPath[0] == '/') {
        removeDuplicateSlashes(&pathString);
        return new std::string(pathString);
    }
    std::string path = cwdString + '/' + pathString;
    removeDuplicateSlashes(&path);
    return new std::string(path);
}

static void ExecuteSyscall(int syscallNumber) {
    int arg1 = machine->ReadRegister(4), arg2 = machine->ReadRegister(5),
        arg3 = machine->ReadRegister(6);

    switch (syscallNumber) {
        case SC_Create: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            buffer[MAX_STRING_SIZE - 1] = '\0';
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            int result = fileSystem->Create(dirPath->c_str());
            machine->WriteRegister(2, result ? 0 : -1);
            break;
        }

        case SC_Open: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            buffer[MAX_STRING_SIZE - 1] = '\0';
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            OpenFile *f = fileSystem->Open(dirPath->c_str());
            int fd = currentThread->AddOpenFile(f);
            if (fd < 0) { // user can open fd0 and fd1
                delete f;
            }
            machine->WriteRegister(2, (int)fd); // either fd or -1
            break;
        }




        case SC_Read: {
            int userAddr = arg1;
            int n_bytes = arg2; // nb of bytes
            int fd = arg3;

            if (n_bytes < 0) {
                machine->WriteRegister(2, -1);
                break;
            }

            // fd0 = stdin
            if (fd == 0 && currentThread->isFD0Console) {
                int count = 0;
                bool memError = false;
                for (int i = 0; i < n_bytes; i++) {
                    int ch = synchConsole->SynchGetChar();
                    if (ch == EOF) break;

                    int ok = machine->WriteMem(userAddr + i, 1, ch);
                    if (!ok) {
                        machine->WriteRegister(2, -1);
                        memError = true;
                        break;
                    }
                    count++;
                }

                if (!memError) machine->WriteRegister(2, count);
                break;
            }

            OpenFile *f = currentThread->GetOpenFile(fd);
            if (f == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }

            char kbuf[BUFF_SIZE];
            int total = 0;
            bool memError = false;

            while (total < n_bytes && !memError) {
                int want = n_bytes - total;
                if (want > BUFF_SIZE) want = BUFF_SIZE;

                int got = f->Read(kbuf, want);
                if (got < 0) { // I/O error
                    machine->WriteRegister(2, -1);
                    break;
                }
                if (got == 0) { // EOF
                    break;
                }

                for (int i = 0; i < got; i++) {
                    int ok = machine->WriteMem(userAddr + total + i, 1,
                                            (int)(unsigned char)kbuf[i]);
                    if (!ok) {
                        machine->WriteRegister(2, -1);
                        memError = true;
                        break;
                    }
                }

                if (!memError) total += got;
            }

            if (!memError && machine->ReadRegister(2) != -1) {
                machine->WriteRegister(2, total);
            }
            break;
        }


        case SC_Write: {
            int userAddr = arg1;
            int size = arg2;
            int fd = arg3;

            if (size < 0) {
                machine->WriteRegister(2, -1);
                break;
            }

            // fd1 = stdout
            if (fd == 1 && currentThread->isFD1Console) {
                int count = 0;
                bool memError = false;

                for (int i = 0; i < size; i++) {
                    int tmp;
                    int ok = machine->ReadMem(userAddr + i, 1, &tmp);
                    if (!ok) {
                        machine->WriteRegister(2, -1);
                        memError = true;
                        break;
                    }
                    synchConsole->SynchPutChar((char)tmp);
                    count++;
                }

                if (!memError) machine->WriteRegister(2, count);
                    break;
            }

            OpenFile *f = currentThread->GetOpenFile(fd);
            if (f == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }

            char kbuf[BUFF_SIZE];
            int total = 0;
            bool memError = false;

            while (total < size && !memError) {
                int want = size - total;
                if (want > BUFF_SIZE){
                    want = BUFF_SIZE;}

                for (int i = 0; i < want; i++) {
                    int tmp;
                    int ok = machine->ReadMem(userAddr + total + i, 1, &tmp);
                    if (!ok) {
                        machine->WriteRegister(2, -1);
                        memError = true;
                        break;
                    }
                    kbuf[i] = (char)tmp;
                }

                if (memError) 
                    {break;}

                int wrote = fileSystem->WriteToFile(f, kbuf, want);
                if (wrote < 0) {
                    machine->WriteRegister(2, -1);
                    break;
                }
                if (wrote == 0) 
                    break;

                total += wrote;
            }

            if (!memError && machine->ReadRegister(2) != -1) {
                machine->WriteRegister(2, total);
            }
            break;
        }




        case SC_Close: {
            int fd = arg1;
            int result = currentThread->CloseOpenFile(fd);
            machine->WriteRegister(2, result);
            break;
        }
        case SC_Halt: {
            DEBUG('a', "Shutdown, initiated by user program.\n");
            interrupt->Halt();
            break;
        }
        case SC_Exit: {
            currentThread->space->exitCode = arg1;
            if (arg1 >= 0) {
                DEBUG('a', "Shutdown, with a positive return value: everything's alright.\n");
            } 
            else {
                DEBUG('a', "Shutdown, with a negative return value: error in the system.\n");
                machine->WriteRegister(2, -1);
                ERRNO = arg1;
            }
            interrupt->Halt();
            break;
        }
        case SC_PutChar: {
            synchConsole->SynchPutChar((char)arg1);
            break;
        }
        case SC_GetChar: {
            int ch = synchConsole->SynchGetChar();
            machine->WriteRegister(2, ch);
            break;
        }
        case SC_AsynchGetChar: {
            int ch = synchConsole->AsynchGetChar();
            machine->WriteRegister(2, ch);
            break;
        }
        case SC_GetString: {
            char buffer[MAX_STRING_SIZE];
            synchConsole->SynchGetString(buffer, arg2);
            copyStringToMachine(buffer, arg1, arg2);
            break;
        }
        case SC_CheckEOF: {
            machine->WriteRegister(2, synchConsole->SynchCheckEOF());
            break;
        }
        case SC_GetInt: {
            int number;
            int ret = synchConsole->SynchGetInt(&number);
            machine->WriteRegister(2, ret);
            machine->WriteMem(arg1, sizeof(number), number);
            break;
        }
        case SC_PutString: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            buffer[MAX_STRING_SIZE - 1] = '\0';
            synchConsole->SynchPutString(buffer);
            break;
        }
        case SC_PutInt: {
            synchConsole->SynchPutInt(arg1);
            break;
        }
        case SC_UserThreadCreate: {
            int ret = do_UserThreadCreate(arg1, arg2, arg3);
            machine->WriteRegister(2, ret);
            break;
        }
        case SC_UserThreadExit: {
            do_UserThreadExit();
            break;
        }
        case SC_UserThreadJoin: {
            int ret = do_UserThreadJoin(arg1);
            machine->WriteRegister(2, ret);
            break;
        }
        case SC_SemaphoreCreate: {
            int newSemaphore = currentThread->space->UserSemaphoreCreate(arg2);
            machine->WriteMem(arg1, sizeof(newSemaphore), newSemaphore);
            break;
        }
        case SC_SemaphoreP: {
            int semNumber;
            machine->ReadMem(arg1, sizeof(semNumber), &semNumber);
            int ret = currentThread->space->UserSemaphoreP(semNumber);
            machine->WriteRegister(2, ret);
            break;
        }
        case SC_SemaphoreV: {
            int semNumber;
            machine->ReadMem(arg1, sizeof(semNumber), &semNumber);
            int ret = currentThread->space->UserSemaphoreV(semNumber);
            machine->WriteRegister(2, ret);
            break;
        }
        case SC_ForkExec: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            OpenFile *executable = fileSystem->Open(dirPath->c_str());
            if (executable == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            Thread *newThread = new Thread("forked process");
            AddrSpace *space = new AddrSpace(executable),
                *prevSpace = currentThread->space;
            newThread->space = space;
            delete executable;
            IntStatus prevIntLevel = interrupt->SetLevel(IntOff);
            currentThread->space->AddChildProcess(space);
            currentThread->space = space;
            newThread->Fork(execNewProcess, 0);
            currentThread->space = prevSpace;
            interrupt->SetLevel(prevIntLevel);
            machine->WriteRegister(2, space->GetProcessID());
            break;
        }
        case SC_Join: {
            AddrSpace *process = currentThread->space->GetChildProcess(arg1);
            if (process == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            process->terminationCondVar->P();
            process->terminationCondVar->V();
            int exitCode = process->exitCode;
            machine->WriteMem(arg2, sizeof(exitCode), exitCode);
            machine->WriteRegister(2, 0);
            break;
        }
        case SC_Sbrk: {
            int ret = currentThread->space->Sbrk((unsigned int)arg1); // N.B. We are not sure if the user really passed an unsigned integer here
                                                                      // , so we may have weird results.
            machine->WriteRegister(2, ret);
            break;
        }
        case SC_GetCurrentWorkingDirectory: {
            const char *cwd = currentThread->space->GetCurrentWorkingDirectory();
            copyStringToMachine(cwd, arg1, strlen(cwd) + 1);
            break;
        }
        case SC_SetCurrentWorkingDirectory: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            bool isDirectory;
            bool exists = fileSystem->DoesFileExist(dirPath->c_str(), &isDirectory);
            if (!exists || !isDirectory) {
                machine->WriteRegister(2, -1);
                break;
            }
            currentThread->space->SetCurrentWorkingDirectory(dirPath->c_str());
            machine->WriteRegister(2, 0);
            break;
        }
        case SC_Seek: {
            int fd = arg1, position = arg2;
            OpenFile *f = currentThread->GetOpenFile(fd);
            if (f == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            f->Seek(position);
            machine->WriteRegister(2, 0);
            break;
        }
        case SC_CreateDirectory: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            bool result = fileSystem->CreateDirectory(dirPath->c_str());
            machine->WriteRegister(2, result ? 0 : -1);
            break;
        }
        case SC_Remove: {
            char buffer[MAX_STRING_SIZE];
            copyStringFromMachine(arg1, buffer, sizeof(buffer) - 1);
            std::string *dirPath = appendWorkingDirectory(buffer);
            if (dirPath == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            bool result = fileSystem->Remove(dirPath->c_str());
            machine->WriteRegister(2, result ? 0 : -1);
            break;
        }
        case SC_Tell: {
            int fd = arg1;
            OpenFile *f = currentThread->GetOpenFile(fd);
            if (f == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            machine->WriteRegister(2, f->seekPosition);
            break;
        }
        case SC_GetFileLength: {
            int fd = arg1;
            OpenFile *f = currentThread->GetOpenFile(fd);
            if (f == NULL) {
                machine->WriteRegister(2, -1);
                break;
            }
            machine->WriteRegister(2, f->Length());
            break;
        }
        default: {
            printf("Unexpected user mode syscall %d\n", syscallNumber);
            ASSERT(FALSE);
        }
    }
}

void ExceptionHandler(ExceptionType which) {
    int type = machine->ReadRegister(2);

    if (which == SyscallException) {
        ExecuteSyscall(type);
    } else {
        printf("Unexpected user mode exception %d %d\n", which, type);
        ASSERT(FALSE);
    }

    // LB: Do not forget to increment the pc before returning!
    UpdatePC();
    // End of addition
}