#ifndef FRAME_PROVIDER_H
#define FRAME_PROVIDER_H

#include "copyright.h"
#include "bitmap.h"
#include "synch.h"
#include "utility.h"

class FrameProvider {
  public:
    FrameProvider();
    ~FrameProvider();

    int GetEmptyFrame();
    int NumAvailFrame();
    void ReleaseFrame(int frameNumber);

  private:
    BitMap *bitmap;
    Semaphore *bitmapLock;
};

#endif // FRAME_PROVIDER_H
