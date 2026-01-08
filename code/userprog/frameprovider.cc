#include "frameprovider.h"
#include "copyright.h"
#include "machine.h"
#include "system.h"

FrameProvider::FrameProvider() {
    bitmap = new BitMap(NumPhysPages);
    bitmapLock = new Semaphore("frame bitmap lock", 1);
}

FrameProvider::~FrameProvider() {
    delete bitmap;
    delete bitmapLock;
}

int FrameProvider::GetEmptyFrame() {
    bitmapLock->P();
    const int index = bitmap->Find();
    bitmapLock->V();
    if (index == -1) {
        return -1;
    }
    bzero(&machine->mainMemory[index * PageSize], PageSize);
    DEBUG('a', "Memory frame %d allocated\n", index);
    return index;
}

int FrameProvider::NumAvailFrame() {
    bitmapLock->P();
    const int numClear = bitmap->NumClear();
    bitmapLock->V();
    return numClear;
}

void FrameProvider::ReleaseFrame(int frameNumber) {
    bitmapLock->P();
    bitmap->Clear(frameNumber);
    bitmapLock->V();
    DEBUG('a', "Memory frame %d freed\n", frameNumber);
}