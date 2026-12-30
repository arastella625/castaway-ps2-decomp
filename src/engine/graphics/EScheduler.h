#ifndef ENGINE_GRAPHICS_ESCHEDULER_H
#define ENGINE_GRAPHICS_ESCHEDULER_H

#include "common/types.h"
#include "base/ngc/EThread.h"

class EDL;
class ESyncObject;

// Wii: EScheduler, the thread that hands work to the graphics hardware (ENgcScheduler there).
// Slots in the Wii's order up to the one EEngine::FrameComplete calls.
class EScheduler : public EThread {
public:
    virtual ~EScheduler();
    virtual void Main();
    virtual void Init() = 0;
    virtual void QueueSetupFrameBuffer(int buffer) = 0;
    virtual void QueueDisplayList(EDL *dl, bool wait) = 0;
    virtual void QueueSwapBuffer(int buffer, int retraces) = 0;
    // Wii: an EEvent&; EEngine passes a semaphore, so the common base is used here.
    virtual void QueueCompletionEvent(ESyncObject &event) = 0;
};

extern EScheduler *_pSched; // 0x4A3FA0

#endif
