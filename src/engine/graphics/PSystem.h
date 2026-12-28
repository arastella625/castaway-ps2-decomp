#ifndef ENGINE_GRAPHICS_PSYSTEM_H
#define ENGINE_GRAPHICS_PSYSTEM_H

#include "common/types.h"

// The particle systems, a C library on Wii too: ChangeHouseUnloadHouse::Reset's calls and the
// lists of emitters. The structs' names and fields are ours.
extern "C" {
struct LLNode {
    LLNode *mNext; // 0x00
    LLNode *mPrev; // 0x04
    void *mData;   // 0x08
    int mFlags;    // 0x0C  negative: not from the pool; bit 30: the list must not free mData
};

struct LLList {
    u8 pad_0x0[0x84];
    int mCount;              // 0x84
    LLNode *mHead;           // 0x88
    LLNode *mTail;           // 0x8C
    LLNode *mCurrent;        // 0x90  where a walk of the list stands
    void (*mFree)(void **data); // 0x94
};

// A pool's items, each behind this header, on a list in use and a list of free ones.
struct MemPoolItem {
    MemPoolItem *mNext; // 0x00
    MemPoolItem *mPrev; // 0x04
    u32 pad_0x8[2];
};

struct MemPool {
    u32 pad_0x0[2];
    int mUsed;          // 0x08
    MemPoolItem *mFreeItems; // 0x0C
    MemPoolItem *mUsedItems; // 0x10
};

struct PSystem {
    LLList *mEmitters; // 0x00
};

// What an emitter's particles are like.
struct PEmitterType {
    u8 pad_0x0[0x108];
    u32 mFlags; // 0x108  which ParticleProcess function draws them
};

struct PEmitter {
    u8 pad_0x0[0x50];
    int mFlags;        // 0x50  PEmitterReset sets bits 1 and 2
    LLList *mParticles; // 0x54
    f32 field_0x58;    // 0x58
    u8 pad_0x5c[0x20];
    int mUpdatesLeft;  // 0x7C  PEmitterSubmitParticles counts it down
    u8 pad_0x80[4];
    f32 field_0x84;    // 0x84
    PEmitterType *mType; // 0x88
    LLNode *mNode;     // 0x8C  its place in the system's list
    u8 pad_0x90[4];
    void (*mBeforeSubmit)(void *context); // 0x94
    void (*mAfterSubmit)(void *context);  // 0x98
    u8 pad_0x9c[4];
    void *mSubmitContext; // 0xA0
    void (*mOnRemove)(void *context); // 0xA4  PSystemClean calls it
    void *mContext;    // 0xA8
    u8 pad_0xac[0xc];
    PSystem *mSystem;  // 0xB8
};

// Wii's names.
extern MemPool *g_LLNodeMemPool; // 0x49FE44
extern MemPool *g_pParticlePool; // 0x582070

void LLRemoveNode(LLList *list, LLNode *node); // 0x40BA80
void *MemPoolAlloc(MemPool *pool);             // 0x40BB08  name ours
int MemPoolFree(MemPool *pool, void *block);   // 0x40BB58  name ours; -1 with nothing in use
// Name ours: the name list has this one as LLRemoveNode, which on Wii is only the unlinking.
void LLDeleteNode(LLList *list, LLNode *node); // 0x40BA08
void PEmitterSubmitParticles(PEmitter *emitter, f32 dt); // 0x3FFA90
void PEmitterReset(PEmitter *emitter);         // 0x3FFBE0
void PEmitterDestroy(PEmitter **emitter);      // 0x3FFD20
void PEmitterUnReg(PSystem *system, PEmitter *emitter); // 0x40BCB8
void PSystemIsEmpty(PSystem *system); // 0x40BC78
void PSystemClean(PSystem *system);   // 0x40BBD8
}

// Wii's names: they move an emitter's particles and draw them, one for each kind.
void ParticleProcess(PEmitter *emitter, f32 dt);      // 0x3FE770
void ParticleProcessType0(PEmitter *emitter, f32 dt); // 0x3FEC80
void ParticleProcessType1(PEmitter *emitter, f32 dt); // 0x3FF4C0
void ParticleProcessType2(PEmitter *emitter, f32 dt); // 0x3FF8F0

// Wii's names for the three.
extern PSystem *g_pParticleSystem;        // 0x582058
extern PSystem *g_pParticleWeatherSystem; // 0x58205C
extern PSystem *g_pParticleModelSystem;   // 0x582060

#endif
