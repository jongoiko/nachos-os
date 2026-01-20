// addrspace.cc
//      Routines to manage address spaces (executing user programs).
//
//      In order to run a user program, you must:
//
//      1. link with the -N -T 0 option
//      2. run coff2noff to convert the object file to Nachos format
//              (Nachos object code format is essentially just a simpler
//              version of the UNIX executable object code format)
//      3. load the NOFF file into the Nachos file system
//              (if you haven't implemented the file system yet, you
//              don't need to do this last step)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation
// of liability and disclaimer of warranty provisions.

#include "addrspace.h"
#include "copyright.h"
#include "noff.h"
#include "system.h"
#include "synch.h"
#include "synchconsole.h"



#include <strings.h> /* for bzero */

//----------------------------------------------------------------------
// SwapHeader
//      Do little endian to big endian conversion on the bytes in the
//      object file header, in case the file was generated on a little
//      endian machine, and we're now running on a big endian machine.
//----------------------------------------------------------------------

static void SwapHeader(NoffHeader *noffH) {
    noffH->noffMagic = WordToHost(noffH->noffMagic);
    noffH->code.size = WordToHost(noffH->code.size);
    noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
    noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
    noffH->initData.size = WordToHost(noffH->initData.size);
    noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
    noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
    noffH->uninitData.size = WordToHost(noffH->uninitData.size);
    noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
    noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);
}

static void ReadAtVirtual(OpenFile *executable, int virtualaddr, int numBytes,
        int position, TranslationEntry *pageTable, unsigned numPages) {
    char buffer[numBytes];
    executable->ReadAt(buffer, numBytes, position);
    // The following is a "hack" to make WriteMem use pageTable for virtual
    // address translation: we write the page table to the machine, we do the
    // write, and finally restore the original page table.
    TranslationEntry *prevPageTable = machine->pageTable;
    int prevPageTableSize = machine->pageTableSize;
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
    for (int i = 0; i < numBytes; i++) {
        machine->WriteMem(virtualaddr + i, 1, buffer[i]);
    }
    machine->pageTable = prevPageTable;
    machine->pageTableSize = prevPageTableSize;
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
//      Create an address space to run a user program.
//      Load the program from a file "executable", and set everything
//      up so that we can start executing user instructions.
//
//      Assumes that the object code file is in NOFF format.
//
//      First, set up the translation from program memory to physical
//      memory.  For now, this is really simple (1:1), since we are
//      only uniprogramming, and we have a single unsegmented page table
//
//      "executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------

AddrSpace::AddrSpace(OpenFile *executable){
    NoffHeader noffH;
    unsigned int i, size;

    //kim : Initialize the mutex and condition variables
    counter_lock = new Semaphore("mut_th_count", 1);
    threads_done = new Semaphore("cond_th_count", 0);
    th_counter = 0;

    openFileMap = new BitMap(MAX_OPEN_FILES);

    for (i = 0; i < MAX_OPEN_FILES; i++) {
        openFilesArr[i] = NULL;
    }

    openFileMap->Mark(0);
    openFileMap->Mark(1);

    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);
    if ((noffH.noffMagic != NOFFMAGIC) &&
        (WordToHost(noffH.noffMagic) == NOFFMAGIC))
        SwapHeader(&noffH);
    ASSERT(noffH.noffMagic == NOFFMAGIC);

    // how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size +
           UserStackSize; // we need to increase the size
    // to leave room for the stack
    numPages = divRoundUp(size, PageSize);
    size = numPages * PageSize;

    ASSERT(numPages <= NumPhysPages); // check we're not trying
    // to run anything too big --
    // at least until we have
    // virtual memory

    const int numStacks = 4;
    size += UserStackSize * numStacks;
    numPages = divRoundUp(size, PageSize);
    maxUserThreads = numStacks + 1;
    userStacksBitmap = new BitMap(maxUserThreads);
    userStacksBitmapLock = new Semaphore("user stack bitmap lock", 1);
    ASSERT(numPages <= NumPhysPages);
    // Also setup the some other variables used later for thread creations
    userThreadStates = new std::map<int, ThreadStateInfo*>();
    currThreadID = 0;
    currThreadIDLock = new Semaphore("thread counter lock", 1);

    numRunningProcessesLock->P();
    processID = numCreatedProcesses;
    numRunningProcesses++;
    numCreatedProcesses++;
    numRunningProcessesLock->V();

    DEBUG('a', "Initializing address space, num pages %d, size %d, %d user "
        "stacks\n", numPages, size, maxUserThreads);
    // first, set up the translation
    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
        pageTable[i].virtualPage = i; // for now, virtual page # = phys page #
        pageTable[i].physicalPage = frameProvider->GetEmptyFrame();
        pageTable[i].valid = TRUE;
        pageTable[i].use = FALSE;
        pageTable[i].dirty = FALSE;
        pageTable[i].readOnly = FALSE; // if the code segment was entirely on
        // a separate page, we could set its
        // pages to be read-only
    }
    brkLock = new Semaphore("brk lock", 1);
    brk = pageTable[numPages - 1].virtualPage;

    userSemaphoresLock = new Semaphore("user semaphores lock", 1);

    childrenProcesses = new std::map<int, AddrSpace*>();
    childrenProcessesLock = new Semaphore("children processes lock", 1);

    terminationCondVar = new Semaphore("termination condition variable", 0);

    // then, copy in the code and data segments into memory
    if (noffH.code.size > 0) {
        DEBUG('a', "Initializing code segment, at 0x%x, size %d\n",
              noffH.code.virtualAddr, noffH.code.size);
        ReadAtVirtual(executable, noffH.code.virtualAddr, noffH.code.size,
            noffH.code.inFileAddr, pageTable, numPages);
    }
    if (noffH.initData.size > 0) {
        DEBUG('a', "Initializing data segment, at 0x%x, size %d\n",
              noffH.initData.virtualAddr, noffH.initData.size);
        ReadAtVirtual(executable, noffH.initData.virtualAddr, noffH.initData.size,
            noffH.initData.inFileAddr, pageTable, numPages);
    }

    currentWorkingDirectoryLock = new Semaphore("cwd lock", 1);
    currentWorkingDirectory = "/";

}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
//      Dealloate an address space.  Nothing for now!
//----------------------------------------------------------------------

AddrSpace::~AddrSpace() {
    // LB: Missing [] for delete
    // delete pageTable;
    delete[] pageTable;
    delete counter_lock;
    delete threads_done;
    delete brkLock;
    delete currentWorkingDirectoryLock;

    for (int i=0; i<MAX_OPEN_FILES; i++){
        if (openFilesArr[i]){ // if the file is open 
            delete openFilesArr[i];
        }
    }
    delete openFileMap; // delete bitmap 

    // End of modification
}

//----------------------------------------------------------------------
// AddrSpace::InitRegisters
//      Set the initial values for the user-level register set.
//
//      We write these directly into the "machine" registers, so
//      that we can immediately jump to user code.  Note that these
//      will be saved/restored into the currentThread->userRegisters
//      when this thread is context switched out.
//----------------------------------------------------------------------

void AddrSpace::InitRegisters() {
    int i;

    for (i = 0; i < NumTotalRegs; i++)
        machine->WriteRegister(i, 0);

    // Initial program counter -- must be location of "Start"
    machine->WriteRegister(PCReg, 0);

    // Need to also tell MIPS where next instruction is, because
    // of branch delay possibility
    machine->WriteRegister(NextPCReg, 4);

    // Set the stack register to the > of the address space, where we
    // allocated the stack; but subtract off a bit, to make sure we don't
    // accidentally reference off the >!
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    DEBUG('a', "Initializing stack register to %d\n", numPages * PageSize - 16);
}

//----------------------------------------------------------------------
// AddrSpace::SaveState
//      On a context switch, save any machine state, specific
//      to this address space, that needs saving.
//
//      For now, nothing!
//----------------------------------------------------------------------

void AddrSpace::SaveState() {
    pageTable = machine->pageTable;
    numPages = machine->pageTableSize;
}

//----------------------------------------------------------------------
// AddrSpace::RestoreState
//      On a context switch, restore the machine state so that
//      this address space can run.
//
//      For now, tell the machine where to find the page table.
//----------------------------------------------------------------------

void AddrSpace::RestoreState() {
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
}

int AddrSpace::GetNewThreadStackID() {
    userStacksBitmapLock->P();
    const int id = userStacksBitmap->Find();
    userStacksBitmapLock->V();
    DEBUG('a', "Allocating new user thread with ID %d\n", id);
    return id;
}

int AddrSpace::GetThreadStackIDStackTop(int threadStackID) {
    ASSERT(threadStackID >= 0 && threadStackID < (int)maxUserThreads);
    const int topAddress = numPages * PageSize;
    return topAddress - threadStackID * UserStackSize - 16;
}

void AddrSpace::FinishThread(int threadStackID) {
    // Deallocate the stack
    ASSERT(threadStackID >= 0 && threadStackID < (int)maxUserThreads);
    DEBUG('a', "Deallocating user thread with ID %d\n", threadStackID);
    userStacksBitmapLock->P();
    userStacksBitmap->Clear(threadStackID);
    userStacksBitmapLock->V();

    // Signal to every thread waiting on it (and future ones) that it is finished
    ThreadStateInfo *thSem = currentThread->space->GetThreadIDStateInfo(currentThread->threadID);
    thSem->lock->P();
    // We post for all the threads that are waiting for this one to finish
    for (int i = 0; i < thSem->numThreadWaiting; i++) {
        thSem->state->V();
    }
    // We declare to all future thread that want to wait on this one that it is already finished
    thSem->finished = true;
    thSem->lock->V();
}

int AddrSpace::GetNewThreadID() {
    currThreadIDLock->P();
    int ret = currThreadID++;
    (*userThreadStates)[ret] = new ThreadStateInfo{false, new Semaphore("thread termination lock", 0), 0, new Semaphore("thread info structure lock", 1)};
    currThreadIDLock->V();
    return ret;
}

ThreadStateInfo *AddrSpace::GetThreadIDStateInfo(int threadID) {
    if (userThreadStates->find(threadID) == userThreadStates->end())
        // Make sure that we have a valid threadIDs 
    { 
        return NULL;
    } 
    else 
    {
        return userThreadStates->at(threadID);
    }
}

int AddrSpace::UserSemaphoreCreate(int n) {
    userSemaphoresLock->P();
    userSemaphores.push_back(new Semaphore("user semaphore", n));
    userSemaphoresLock->V();
    return userSemaphores.size() - 1;
}

int AddrSpace::UserSemaphoreP(int semaphoreNumber) {
    if (semaphoreNumber < 0 || (unsigned)semaphoreNumber >= userSemaphores.size()) {
        return -1;
    }
    userSemaphores[semaphoreNumber]->P();
    return 0;
}

int AddrSpace::UserSemaphoreV(int semaphoreNumber) {
    if (semaphoreNumber < 0 || (unsigned)semaphoreNumber >= userSemaphores.size()) {
        return -1;
    }
    userSemaphores[semaphoreNumber]->V();
    return 0;
}

int AddrSpace::GetThreadCount() {
    return th_counter;
}

void AddrSpace::wait_for_threads() {
    while (GetThreadCount() > 1) {
        // Wait for all threads to finish
        threads_done->P();
    }
}

void AddrSpace::cond_signal() {
    threads_done->V();
}

void AddrSpace::FreePages() {
    for (unsigned i = 0; i < numPages; i++) {
        if (pageTable[i].valid) {
            frameProvider->ReleaseFrame(pageTable[i].physicalPage);
        }
    }
}

int AddrSpace::GetProcessID() {
    return processID;
}

void AddrSpace::AddChildProcess(AddrSpace *child) {
    childrenProcessesLock->P();
    childrenProcesses->insert({child->GetProcessID(), child});
    childrenProcessesLock->V();
}

AddrSpace *AddrSpace::GetChildProcess(int pid) {
    AddrSpace *child = NULL;
    childrenProcessesLock->P();
    if (childrenProcesses->count(pid)) {
        child = childrenProcesses->at(pid);
    }
    childrenProcessesLock->V();
    return child;
}

int AddrSpace::Sbrk(unsigned int n) {
    brkLock->P();
    // Compute the new number of required pages
    unsigned int newNumPages = (brk + 1) + n;
    if(newNumPages > NumPhysPages){
        return -1;
        DEBUG('a', "Trying to allocate %d pages, which is bigger than the number of physical pages: %d\n");
        brkLock->V();
    }
    // Fill the new page tables with the previous table entries
    TranslationEntry *newPageTable = new TranslationEntry[newNumPages];
    for (unsigned int i = 0; i <= brk; i++) {
        newPageTable[i].virtualPage = pageTable[i].virtualPage;
        newPageTable[i].physicalPage = pageTable[i].physicalPage;
        newPageTable[i].valid = pageTable[i].valid;
        newPageTable[i].use = pageTable[i].use;
        newPageTable[i].dirty = pageTable[i].dirty;
        newPageTable[i].readOnly = pageTable[i].readOnly;
    }
    // Update the addrspace and the machine
    delete[] pageTable;
    pageTable = newPageTable;
    numPages = newNumPages;
    RestoreState();
    // Perform the allocation of the new pages
    for (unsigned int i = 1; i <= n; i++) {
        pageTable[brk + i].virtualPage = brk + i;
        pageTable[brk + i].physicalPage = frameProvider->GetEmptyFrame();
        pageTable[brk + i].valid = TRUE;
        pageTable[brk + i].use = FALSE;
        pageTable[brk + i].dirty = FALSE;
        pageTable[brk + i].readOnly = FALSE;
    }
    int startAddress = (brk + 1) * PageSize;
    brk = pageTable[newNumPages - 1].virtualPage;
    brkLock->V();
    return startAddress;
}

const char* AddrSpace::GetCurrentWorkingDirectory() {
    currentWorkingDirectoryLock->P();
    const char *cwd = currentWorkingDirectory;
    currentWorkingDirectoryLock->V();
    return cwd;
}

void AddrSpace::SetCurrentWorkingDirectory(const char *dir) {
    currentWorkingDirectoryLock->P();
    currentWorkingDirectory = dir;
    currentWorkingDirectoryLock->V();
}
int AddrSpace::AddOpenFile(OpenFile* f) {
    if (f == NULL) return -1;

    int fd = openFileMap->Find();
    if (fd == -1) return -1;

    openFilesArr[fd] = f;
    return fd;
}

OpenFile* AddrSpace::GetOpenFile(int fd) { // check if it is set in bitmap too
    if (fd < 0 || fd >= MAX_OPEN_FILES) {
        return NULL;
    }
    if (!openFileMap->Test(fd)) {
        return NULL;
    }
    return openFilesArr[fd];
}

int AddrSpace::CloseOpenFile(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES) {
        return -1;
    }
    if (!openFileMap->Test(fd)) {
        return -1;
    }

    delete openFilesArr[fd];
    openFilesArr[fd] = NULL;
    openFileMap->Clear(fd);
    return 0;
}
