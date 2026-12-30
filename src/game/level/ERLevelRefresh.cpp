#include "engine/graphics/EInstance.h"
#include "game/level/EResource.h"
#include "game/level/ERLevel.h"

// Reads the level again from its file: takes the instances of the new copy over, and the lists of
// roofs and the two others, then lets the copy go.
void ERLevel::Refresh(EFile *file)
{
    if (file) {
        DestroyInstancesOriginallyReadByLevel();
        DeallocateSub();
        ERLevel *level = AllocAndLoadLevel(*file);
        int i;
        for (i = level->mNumInstances - 1; i >= 0; i--) {
            level->mInstances[i]->mLevel = 0;
            AddInstanceToLevelHead(level->mInstances[i]);
            PrepareInstance(level->mInstances[i]);
            level->mInstances[i]->mInstanceFlags |= 0x2000;
        }
        for (i = 0; i < level->mNumRoofs; i++) {
            mRoofs[i] = level->mRoofs[i];
            level->mRoofs[i] = 0;
            mNumRoofs++;
        }
        for (i = 0; i < level->mNumInstances2adec; i++) {
            mInstances2adf0[i] = level->mInstances2adf0[i];
            level->mInstances2adf0[i] = 0;
            mNumInstances2adec++;
        }
        // BUG: counts against this level's own list, which DeallocateSub has emptied, so the new
        // copy's entries are never taken (Wii too).
        for (i = 0; i < mNumInstances2afac; i++) {
            mInstances2afb0[i] = level->mInstances2afb0[i];
            level->mInstances2afb0[i] = 0;
            mNumInstances2afac++;
        }
        level->mNumRoofs = 0;
        level->mNumInstances2adec = 0;
        level->mNumInstances2afac = 0;
        level->mNumInstances = 0;
        level->DelRef();
        field_0x2ad10 = 0;
    }
}
