#ifndef APTACTIONS_H
#define APTACTIONS_H

#include "common/types.h"

// Wii: AptAction_TryCatchFinallyBlock, the loaded form of an ActionTry record. The blocks
// follow it. The field names are ours, the methods' are the Wii's.
struct AptAction_TryCatchFinallyBlock {
    int mTrySize;                 // 0x00
    int mCatchSize;               // 0x04
    int mFinallySize;             // 0x08
    unsigned char mFlags;         // 0x0C: bit 0 has a catch block, bit 1 a finally block, bit 2
                                  // the caught value goes to mRegister, not to mName
    u8 pad_0xD[0x2];
    unsigned char mRegister; // 0x0F
    const char *mName;       // 0x10

    const unsigned char *getTryBlockBase() const { return (const unsigned char *)(this + 1); }
    const unsigned char *getCatchBlockBase() const { return (const unsigned char *)(this + 1) + mTrySize; }
    const unsigned char *getFinallyBlockBase() const
    {
        return (const unsigned char *)(this + 1) + mTrySize + mCatchSize;
    }
    int hasCatchBlock() const { return mFlags & 1; }
    int hasFinallyBlock() const { return (mFlags >> 1) & 1; }
    int putCaughtObjectInRegister() const { return (mFlags >> 2) & 1; }
};

// Wii: AptAction_GetURL. The pointers are offsets from the movie's data until resolved, as in
// the other records.
struct AptAction_GetURL {
    const char *mUrl;    // 0x0
    const char *mTarget; // 0x4
};

// What the loader puts in a function's constant pool until the function is defined.
#define APT_NO_CONSTANT_COUNT 0x98765432
#define APT_NO_CONSTANT_ITEMS 0x12345678

// An action's operands start at the next multiple of four, and the loader has turned them
// into a struct (resolveStream).
static inline const unsigned char *alignStream(const unsigned char *stream)
{
    return (const unsigned char *)(((unsigned int)stream + 3) & 0xFFFFFFFC);
}

#endif
