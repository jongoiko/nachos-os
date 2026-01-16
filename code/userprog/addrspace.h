// addrspace.h
//      Data structures to keep track of executing user programs
//      (address spaces).
//
//      For now, we don't keep any information about address spaces.
//      The user level CPU state is saved and restored in the thread
//      executing the user program (see thread.h).
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation
// of liability and disclaimer of warranty provisions.

#ifndef ADDRSPACE_H
#define ADDRSPACE_H

#include <map>
#include "bitmap.h"
#include "copyright.h"
#include "filesys.h"
#include "translate.h"
#include "synch.h"
#include <vector>

#define UserStackSize 256 // increase this as necessary!
#define MAX_OPEN_FILES 10

// Structure to store information about the termination of thread : used for joining
typedef struct _ThreadStateInfo {
  bool finished; // boolean to know whether the associated is already finished or not
  Semaphore *state; // the actual semaphore to wait on for joining
  int numThreadWaiting; // the number of threads that are waiting on this semaphore
  Semaphore *lock; // Lock to atomize operations on this structure
} ThreadStateInfo;

class AddrSpace {
  public:
    AddrSpace(OpenFile *executable); // Create an address space,
    // initializing it with the program
    // stored in the file "executable"
    ~AddrSpace(); // De-allocate an address space

    void InitRegisters(); // Initialize user-level CPU registers,
    // before jumping to user code

    void SaveState();    // Save/restore address space-specific
    void RestoreState(); // info on a context switch
    int GetThreadCount(); // step 3 action 2.2
    void wait_for_threads(); // step 3 action 2.2
    void cond_signal(); // step 3 action 2.2

    int th_counter; // step 3 action 2.2
    Semaphore *counter_lock; // step 3 action 2.2
    Semaphore *threads_done; // step 3 action 2.2

    int GetNewThreadStackID();
    int GetThreadStackIDStackTop(int threadStackID);
    void FinishThread(int threadStackID);
    
    int GetNewThreadID();
    ThreadStateInfo *GetThreadIDStateInfo(int threadID);

    int UserSemaphoreCreate(int n);
    int UserSemaphoreP(int semNumber);
    int UserSemaphoreV(int semNumber);

    void FreePages();
    int GetProcessID();
    void AddChildProcess(AddrSpace *child);
    AddrSpace *GetChildProcess(int pid);

    Semaphore *terminationCondVar;
    int exitCode = 0;

    int Sbrk(unsigned int n);

    const char* GetCurrentWorkingDirectory();
    void SetCurrentWorkingDirectory(const char *dir);
        // to connect user and kernel. user -> only fd, kernel -> OpenFile pointer
    // addOpenFile used in Open
    // GetOpenFile used in Read/Write for file descriptor
    // CloseOpenFile used in Close
    int AddOpenFile(OpenFile* f);     // returns fd or -1 , finds a free slot in openFilesArr and adds the OpenFile pointer
    OpenFile* GetOpenFile(int fd);    // returns pointer or NULL , finds the OpenFile pointer associated
                                      // with the file descriptor to read/write
    int CloseOpenFile(int fd);        // 0 ok, -1 error ,
                                      // removes the OpenFile pointer associated with the file descriptor

  private:
    TranslationEntry *pageTable; // Assume linear page table translation
    // for now!
    unsigned int numPages; // Number of pages in the virtual
    // address space
    unsigned int maxUserThreads; // Maximum number of user threads
    BitMap *userStacksBitmap; // Bitmap to keep track of which user threads are
    // currently under use
    Semaphore *userStacksBitmapLock;
    // associate each thread to a semaphore for its termination (N.B. : we can potentially put the integer 
    // within the ThreadStateInfo struct, and use an std::vector instead)
    std::map<int, ThreadStateInfo*> *userThreadStates;
    // counter for the thread IDs
    int currThreadID;
    // currently incrementing the counter for thread ids
    Semaphore *currThreadIDLock;
    std::vector<Semaphore*> userSemaphores; // List of created user semaphores
    Semaphore *userSemaphoresLock;
    int processID;
    // Association of PIDs to the children processes of the address space
    std::map<int, AddrSpace*> *childrenProcesses;
    Semaphore *childrenProcessesLock;
    // variable to keep track of the top of the allocated zone for the process (the stack)
    unsigned int brk;
    // currently doing the memory allocation
    Semaphore *brkLock;
<<<<<<< code/userprog/addrspace.h
    const char *currentWorkingDirectory;
    Semaphore *currentWorkingDirectoryLock;
=======

    // added for step 5, action 2,
    // file descriptor management
    OpenFile* openFilesArr[MAX_OPEN_FILES];
    BitMap* openFileMap;


>>>>>>> code/userprog/addrspace.h
};

#endif // ADDRSPACE_H

/*
draft :
so to implement open syscall, we need to find a free slot in the openFilesArr,
add the OpenFile pointer to that slot using AddOpenFile, and return the file descriptor.

if i want to do fd0 input and fd1 output, i have to treat index 0 and 1 differently,

*/

