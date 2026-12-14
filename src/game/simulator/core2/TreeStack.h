#ifndef GAME_SIMULATOR_CORE2_TREESTACK_H
#define GAME_SIMULATOR_CORE2_TREESTACK_H

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core2/StackElem.h"

class TreeSim;
class ReconBuffer;
class ObjectFolder;

class EAHeap {
public:
    void *MallocWrapper(unsigned int size, int flags);
    void Free(void *block);
    // Wii: MallocAlignedWrapper(size, alignment, offset, flags). The PS2 parameters are 32-bit:
    // EResourceManager::Alloc truncates its 64-bit size to pass it.
    void *MallocAlignedWrapper(unsigned int size, unsigned int alignment, unsigned int offset,
                               int flags); // 0x3BFC60
};
EAHeap *MainHeap();

// The call stack of one TreeSim. Frames live in one block of memory, in order; mFrames holds
// a pointer to each.
class TreeStack {
public:
    u8 *mMemory;                                          // 0x00
    u8 *mMemoryEnd;                                       // 0x04
    eastl::vector<StackElem *, eastl::allocator> mFrames; // 0x08
    TreeSim *mOwner;                                      // 0x18

    TreeStack(TreeSim &owner) : mFrames(eastl::allocator()), mOwner(&owner)
    {
        mMemory = 0;
        mMemoryEnd = 0;
    }
    ~TreeStack()
    {
        MainHeap()->Free(mMemory);
        mMemory = 0;
    }

    void Initialize(int count) { mFrames.reserve(count); }
    void Reset();
    StackElem *GetNthFrame(int index);
    int GetStackSize();
    StackElem *GetNewFrame();
    // Wii: ReconStream(ReconBuffer *, int, BehaviorFinder *). The finder is the object's
    // folder, passed as it is: ObjectFolder::GetBehaviorFinder inlines to the same pointer.
    void ReconStream(ReconBuffer *buffer, int version, ObjectFolder *finder); // 0x1C30B0
    u32 GetMemUsed();
    u32 GetMemReserved();
    void AssignFrames(int count);
    StackElem *MakeNewFrame(u32 size);
    void Push(const StackElem *frame, const s16 *params);
    void Pop();
};

#endif
