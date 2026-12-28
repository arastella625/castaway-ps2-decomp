#include "common/ReconBuffer.h"
#include "game/simulator/core2/TreeStack.h"

// Wii: BehaviorFinder, ObjectFolder's base there; only its first function is known here.
class BehaviorFinder {
public:
    virtual void ReconBehavior(Behavior **behavior, ReconBuffer *buffer, int version); // 0
};

// Before version 25 a frame was its header and four parameters, pushed one by one; nothing was saved
// before 11. Since then the block's size comes first, and each frame streams itself where it goes.
void TreeStack::ReconStream(ReconBuffer *buffer, int version, ObjectFolder *finder)
{
    if (version <= 0xa)
        return;
    if (version < 0x19) {
        buffer->IsReading();
        s16 count;
        buffer->Recon16(&count, 1);
        for (int i = 0; i < count; i++) {
            StackElem frame;
            s16 params[4];
            s16 treeID;
            buffer->Recon16(&treeID, 1);
            frame.SetTreeID(treeID);
            buffer->Recon16(&frame.mNodeIndex, 1);
            buffer->Recon16(&frame.mStackObject, 1);
            buffer->Recon32((int *)&frame.mWaiting, 1);
            s16 unused;
            buffer->Recon16(&unused, 1);
            buffer->Recon16(params, 4);
            ((BehaviorFinder *)finder)->ReconBehavior(&frame.mBehavior, buffer, version);
            frame.mNumLocals = 0;
            frame.mNumParams = 4;
            if (buffer->IsReading())
                Push(&frame, params);
        }
    } else {
        int count = GetStackSize();
        buffer->Recon32(&count, 1);
        int reserved;
        if (!buffer->IsReading())
            reserved = GetMemReserved();
        buffer->Recon32(&reserved, 1);
        if (buffer->IsReading()) {
            mMemory = (u8 *)MainHeap()->MallocWrapper(reserved, 0);
            mMemoryEnd = mMemory + reserved;
            mFrames.erase(mFrames.begin(), mFrames.end());
        }
        for (int i = 0; i < count; i++) {
            if (buffer->IsReading())
                mFrames.push_back(GetNewFrame());
            GetNthFrame(i)->ReconStream(buffer, version, finder);
        }
        if (GetStackSize())
            GetNthFrame(GetStackSize() - 1)->NextFrame();
    }
}
