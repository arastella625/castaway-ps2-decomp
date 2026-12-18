#include "engine/graphics/EDL.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/graphics/ETexture.h"

#pragma implementation "engine/graphics/EDL.h"

#ifdef NON_MATCHING
// tools/asm_filter.py refuses the second loop, whose branch the assembler fills itself, so this
// has no measured count; both loops come out of the compiler as the game has them.
void EDL::Validate()
{
    mAllocs.Validate();
    mEntryAllocs.Validate();
    for (ENodeListNode *node = mTextures.mList.Head(); node; node = node->mNext) {
        ETexture *texture = (ETexture *)node->mData;
        if (texture)
            texture->Validate();
    }
    for (ENodeListNode *node = mDisplayLists.mList.Head(); node; node = node->mNext)
        ((EDL *)node->mData)->Validate();
}
#endif

EDL::~EDL()
{
}

void EDL::operator delete(void *block)
{
    if (g_poolDL.Contains(block)) {
        EMutexLock lock(&g_poolDL.mMutex);
        g_poolDL.Free(block);
    } else {
        MainHeap()->Free(block);
    }
}
